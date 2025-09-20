///Arduino ProMINI ATmega328P (3.3V 8MHz)

#include <OneWire.h>
#include <DallasTemperature.h>
#include <avr/eeprom.h>

//DS18B20
// Data wire is plugged into port 5 on the Arduino
// Setup a oneWire instance to communicate with any OneWire devices (not just Maxim/Dallas temperature ICs)
OneWire oneWire(A0);
// Pass our oneWire reference to Dallas Temperature.
DallasTemperature ds18b20sensors(&oneWire);

#include <SoftwareSerial.h>
SoftwareSerial SIM800(2, 7);    // RX, TX
#define lenbuf 254              //Длина буфера приема 254 300 Для работы с буфером переменные Byte
char response[lenbuf + 1];      //на 1 больше для окончания строки '\0'
unsigned long lastSend=0;       //время последней отправки

unsigned long lastBlink=0; //Время для мигания

unsigned long tout;
unsigned long old_read = 88888; //время последнего чтения показаний
float mesures[2][11];           //10 значений измерений + среднее
#define MAXcount 10             //Количество замеров 10
#define delayread 30000         //Период между замерами
byte signalPower;               //Мощность сигнала, dB
String CSQ;                     //Качество сигнала в попугаях
String u;
boolean OnOff=true;             //Вкл/Выкл
boolean Auto=true;              //Автоматическая работа
unsigned long worklimit=0;      //

void setup()
{
  Auto=eeprom_read_byte(0);

  digitalWrite(13, OnOff);//Выкл
  pinMode(13, OUTPUT);//Выход
  
  //ds18b20
  ds18b20sensors.begin(); ds18b20sensors.setResolution(12); //ds18b20sensors.setWaitForConversion(true);
  ds18b20sensors.setWaitForConversion(true); //Ждем конвертацию

  //  String UCS2ToDecode;
  // Open serial communications and wait for port to open:
  Serial.begin(9600);//На 115200 принимает с ошибками
  SIM800.begin(9600);
  sendATcommand2("AT", "OK", "ERROR", 1000);

//Перемычка между 10 и 11 - включение блока настройки и прошивки sim800
  pinMode(11, OUTPUT);
  digitalWrite(11, LOW);
  pinMode(10, INPUT_PULLUP);
  /*
  if (!digitalRead(10))
  {
  // **************Одноразовые настройки*************
    sendATcommand2("AT+IPR=9600", "OK", "ERROR", 1000);//Задать скорость 9600, по умолчанию 0 = Auto-bauding
    sendATcommand2("AT+CLIP=1", "OK", "ERROR", 15000);//Включить вывод номера, по умолчанию 0
    sendATcommand2("AT+DDET=1", "OK", "ERROR", 1000);//Включить DTMF, по умолчанию 0
    sendATcommand2("AT+CLTS=1", "OK", "ERROR", 1000);//Get Local Timestamp получение времени от оператора, по умолчанию 0
  ///sendATcommand2("AT+CSCLK=2", "OK", "ERROR", 1000);//Автоматический сон, по умолчанию 0
    sendATcommand2("AT+CMGF=1", "OK", "ERROR", 1000);//Выбор формата SMS - text
    sendATcommand2("AT+CMIC=0,14", "OK", "ERROR", 1000);//Усиление микрофона, по умолчанию 10
  
    sendATcommand2("AT&W", "OK", "ERROR", 1000);//Записать в память настройки
  // ***************
  }
*/
while (!digitalRead(10))
{
  if (Serial.available()) SIM800.write(Serial.read());
  if (SIM800.available()) Serial.write(SIM800.read());
}
  pinMode(11, INPUT);
//Конец блока настройки

  while ( sendATcommand2("AT+CREG?", "+CREG: 0,1", "+CREG: 0,5", 1000) == 0 ); //Ожидание регистрации в сети
lastSend = millis();


  //sendATcommand2("AT+CIPSTATUS", "ST1ATE", "ERROR", 3000); //STATE: IP INITIAL
  //  sendATcommand2("AT+CSTT=\"vmi.velcom.by\"", "OK", "ERROR", 3000);
  ///  sendATcommand2("AT+CSTT=\"mts\",\"mts\",\"mts\"", "OK", "ERROR", 3000);//Start Task and Set APN, USER NAME, PASSWORD
  //sendATcommand2("AT+CIPSTATUS", "ST1ATE", "ERROR", 3000); //STATE: IP START
  ///  sendATcommand2("AT+CIICR\r\n","OK", "ERROR", 30000); //Bring Up Wireless Connection with GPRS or CSD
  //sendATcommand2("AT+CIPSTATUS", "ST1ATE", "ERROR", 3000); //STATE: IP GPRSACT
  ///  sendATcommand2("AT+CIFSR\r\n", ".", "ERROR", 10000); //Get Local IP Address
  //sendATcommand2("AT+CIPSTATUS", "ST1ATE", "ERROR", 3000); //STATE: IP STATUS

  /*
    sendATcommand2("AT+CUSD=1,\"*100#\"", "OK", "ERROR", 20000);//Баланс AT+CUSD=1,"*100#"
    UCS2ToDecode=String(response);
    if (UCS2ToDecode.indexOf("+CUSD:")!=-1)
    {
      UCS2ToDecode=UCS2ToDecode.substring(UCS2ToDecode.indexOf('"')+1);
      Serial.println(UCS2ToString(UCS2ToDecode));
    }
  */
// при ошибке  sendATcommand2("AT+CFUN=1,1","","",0);//ребут SIM800L
}

void loop()
{
  if (SIM800.available()) //При вводе в терминале комманды ДОБАВЛЯТЬ конец строки
  {
    uint16_t x = 0;
    memset(response, '\0', lenbuf);
    tout = millis();
    do
    {
      if (SIM800.available())
      {
        tout = millis();
        response[x++] = SIM800.read();
        //Serial.print(response[x-1],HEX); Serial.print(' ');
      }
    }
    while ((millis() - tout) < 100 && x != lenbuf);

    Serial.print(F("*SIM800 "));
    Serial.print(x);
    Serial.println(F(" char:["));
    Serial.print(response);
    //      Serial.println(byte(response[x-4]));
    //    Serial.println(byte(response[x-3]));
    //  Serial.println(byte(response[x-2]));
    // Serial.println(byte(response[x-1]));
    // Serial.println(byte(response[x]));
    Serial.println(F("]*"));
    {
      String Receive = String(response);
      if (Receive.indexOf("+CUSD:") != -1) //USSD ответ
      {
        //     if (Receive.substring(Receive.indexOf("\", ")+3,Receive.indexOf("\", ")+5)=="15") //если последнее 15 - режим ANSI
        if (Receive.indexOf("\", 15") != -1) //если последнее 15 - режим ANSI
          Serial.println( Receive.substring(Receive.indexOf('"') + 1, Receive.lastIndexOf('"')) );
        else
          Serial.println(UCS2ToString( Receive.substring(Receive.indexOf('"') + 1, Receive.lastIndexOf('"')) ));
      }

      if (Receive.indexOf("+CMTI:") != -1) //пришло SMS
      //Это сообщение может быть пропущено. Надо сделать периодическую проверку наличия СМС
      {
        sendATcommand2("AT+CMGR="+Receive.substring(Receive.indexOf(',') + 1), "OK", "ERROR", 5000);//Читаем полученное SMS
        Receive = String(response);
        //Для кирилицы
//        Serial.println(UCS2ToString( Receive.substring(Receive.indexOf("\"\r\n") + 3, Receive.lastIndexOf("\r\n\r\n")) ));
        //Для латиницы
        Receive=(            ( Receive.substring(Receive.indexOf("\"\r\n") + 3, Receive.lastIndexOf("\r\n\r\n")) ));
        //Реакция на СМС
        if (Receive.indexOf("Start") != -1) Serial.println(F("*START*"));
        if (Receive.indexOf("Stop") != -1) Serial.println(F("*STOP*"));
        sendATcommand2("AT+CMGDA=\"DEL ALL\"", "OK", "ERROR", 5000);//Удаляем все SMS
      }

////////Проверить:выходило сообщение   +SAPBR 1: DEACT
//      if (Receive.indexOf("+PDP: DEACT") != -1) sendATcommand2("AT+CIPSHUT", "SHUT OK", "ERROR", 1000);
      if (Receive.indexOf("PDP: DEACT") != -1) sendATcommand2("AT+CIPSHUT", "SHUT OK", "ERROR", 1000);

      /*    if (Receive.indexOf("UNDER-VOLTAGE WARNNING")!=-1 || Receive.indexOf("OVER-VOLTAGE POWER DOWN")!=-1) //напряжение вне диапазона
          {
            HttpGET("http://api.thingspeak.com/update?api_key=XVI88LRGB4DZK3QO&status="+Receive);
          }
      */
 //     if (Receive.indexOf("+CLIP: \"+375297337736") != -1) //Автоответ
      if (Receive.indexOf("+CLIP: \"+375") != -1) //Автоответ на любой из Беларуси
      {
        sendATcommand2("ATA", "OK", "NO CARRIER", 1000);
//##        sendATcommand2("AT+CMUT=1", "OK", "ERROR", 1000);//выкл микрофон. При этом не работают голосовые сообщения!!!!!!!!!
      }
      if (Receive.indexOf("+DTMF:") != -1) //Прием тонового сигнала
      {
        if (Receive.indexOf("1") != -1) //+DTMF: 1
        {
//          sendATcommand2("AT+VTS=\"1,2,3\"", "OK", "ERROR", 20000);//Отправка тонового сигнала
          OnOff=false;//Вкл
          worklimit=millis();
          Auto=false;
        }
        if (Receive.indexOf("2") != -1)
        {
          OnOff=true;//Выкл
          Auto=false;
        }
        if (Receive.indexOf("3") != -1)
        {
          Auto=true;
        }
        if (Receive.indexOf("5") != -1)
        {
          eeprom_update_byte(0, Auto);
          sendATcommand2("AT+CREC=4,\"C:\\User\\5.amr\",1,100", "+CREC:", "ERROR", 10000);//Настройки сохранены

//##          sendATcommand2("AT+CMUT=0", "OK", "ERROR", 1000);//вкл микрофон
        }
        if (Receive.indexOf("#") != -1)
        {
          sendATcommand2("ATH", "OK", "ERROR", 20000);
        }
        digitalWrite(13, OnOff);
//        eeprom_update_byte(0, Auto);
        if (OnOff) sendATcommand2("AT+CREC=4,\"C:\\User\\1.amr\",1,100", "+CREC:", "ERROR", 10000);//Насос выключен
          else  sendATcommand2("AT+CREC=4,\"C:\\User\\2.amr\",1,100", "+CREC:", "ERROR", 10000);//Насос работает
        if (Auto) sendATcommand2("AT+CREC=4,\"C:\\User\\3.amr\",1,100", "+CREC:", "ERROR", 10000);//Режим автоматический
          else  sendATcommand2("AT+CREC=4,\"C:\\User\\4.amr\",1,100", "+CREC:", "ERROR", 10000);//Режим ручной
      }
    }
  }

  while (Serial.available()) //При вводе в терминале комманды НЕ добавлять конец строки только NL (Новая строка)
  {
    String serialRX = Serial.readString();// read the incoming data as string
    //   serialRX.trim();
    //    serialRX= Serial.readStringUntil('\n');// read the incoming data as string
    Serial.print(F("*Serial: "));
    Serial.println(serialRX);

    if (serialRX == "go\n") lastSend = lastSend - 3600000; //внеочередная отправка
    else if (serialRX == "loc\n")
    {
      // Google отключил функцию   sendATcommand2("AT+CIPGSMLOC=1,1", "OK", "ERROR", 20000);//+CIPGSMLOC:<locationcode>[,<longitude>,<latitude>,<date>,<time>] //+CIPGSMLOC: 0,29.211287,52.027836,2019/04/20,06:25:27
      //Почемуто перестало работать (прошивка SIM800?)      sendATcommand2("AT+CLBS=4,1", "OK", "ERROR", 20000);//+CLBS:<locationcode>[,<longitude>,<latitude>,<acc>,<date>,<time>] //+CLBS: 0,29.214081,52.031048,550,19/04/20,09:25:47
    }
    else if (serialRX == "test\n")
    {
      sendATcommand2("AT+VTS=\"1\"", "OK", "ERROR", 20000);//DTMF and Tone Generation
      Serial.println(F("=test="));
    }
    else
      SIM800.print(serialRX);
  }

  //Из терминала всё в SIM800
  //  if (Serial.available()) SIM800.write(Serial.read());

//!!!!!!!!!!!!!!!!!
//Удалить это - тест на работоспособность миганием
if (millis() - lastBlink >= 1000)
{
  OnOff=!OnOff;
  digitalWrite(13, OnOff);
  lastBlink=millis();
}
//!!!!!!!!!!!!!!!!!

  if (millis() - old_read >= delayread)
  {
    old_read = millis();
    for (int i = 0; i <= 1; i++)
      for (int j = 0; j <= 8; j++)
        mesures[i][j] = mesures[i][j + 1];

    ds18b20sensors.requestTemperatures(); // Send the command to get temperatures
    mesures[0][9] = ds18b20sensors.getTempCByIndex(1); //T01
    mesures[1][9] = ds18b20sensors.getTempCByIndex(0); //T02
    Serial.println(mesures[0][9]);
    Serial.println(mesures[1][9]);
/*    //Защита от ошибок
    if (mesures[0][9]<=DEVICE_DISCONNECTED_C)
    {
      mesures[0][9]=mesures[0][8]; //Если измерение не достоверно, принимаем значение предыдущего
      Serial.println("DEVICE_DISCONNECTED_C");
//ошибка      if (millis() - lastSend < 15000) lastSend=lastSend+30000; //Если первое измерение не достоверно
    }
*/
    for (int i = 0; i <= 1; i++)
    {
      float bad_min, bad_max;
      bad_min=mesures[i][0];
      bad_max=mesures[i][0];
      mesures[i][10] = mesures[i][0];
      for (int j = 1; j <= 9; j++)
      {
        if(bad_min>mesures[i][j]) bad_min=mesures[i][j];
        if(bad_max<mesures[i][j]) bad_max=mesures[i][j];
        mesures[i][10] += mesures[i][j]; //Сумма 10-ти измерений
      }
      mesures[i][10] =(mesures[i][10]-bad_min-bad_max)/ (MAXcount-2);//Среднее значение из 8-ми
    }

    sendATcommand2("AT+CSQ", "OK", "ERROR", 1000);//Мощность сигнала
    CSQ = String(response);
    CSQ = CSQ.substring(CSQ.indexOf(' ') + 1, CSQ.indexOf(','));
    signalPower = CSQ.toInt();
    CSQ=String(-113 + 2 * signalPower); //Преобразование в dB
    Serial.print(CSQ + "dB ");
    if (signalPower <= 9) Serial.println(F("Marginal"));
    else
    if (signalPower <= 14) Serial.println(F("OK"));
    else
    if (signalPower <= 19) Serial.println(F("Good"));
    else
    if (signalPower >= 20) Serial.println(F("Excellent"));
//    Serial.println(CSQ + "dB (<=-95 Marginal, <=-85 OK, <=-75 Good, >=-73 Excellent)");
    Serial.print(F("OnOff/Auto "));Serial.print(!OnOff);Serial.println(Auto);
  }

  if (millis() - lastSend > 300000)
  {
    lastSend = millis();
    sendATcommand2("AT+CCLK?", "OK", "ERROR", 1000);//Проверка времени AT+CCLK="19/05/06,00:01:52+08" (+2 часа)
    String Time = String(response);
    Time = Time.substring(Time.indexOf('"') + 1, Time.lastIndexOf('"'));
    byte hh=(Time.substring(9, 11)).toInt();
    byte mi=(Time.substring(12, 14)).toInt();
    byte dd=(Time.substring(6, 8)).toInt();
    byte mm=(Time.substring(3, 5)).toInt();
    byte yy=(Time.substring(0, 2)).toInt();
    byte DoW=day_of_week(dd, mm, yy);
    Serial.print(F("day_of_week: ")); Serial.println(DoW);

    //Отключение по таймауту
    if (worklimit && millis()-worklimit>3600000)
    {
      OnOff=true;//Выкл
      worklimit=0;
    }
    //Работа по расписанию
    if(!worklimit && Auto && (DoW==4||DoW==6||DoW==7))
    {
      switch (hh*60+mi)
      {
        case 600 ... 720: OnOff=false; break;//Вкл
        case 780 ... 930: OnOff=false; break;//Вкл
        default: OnOff=true; break;//Выкл
      }
    }
    digitalWrite(13, OnOff);

    sendATcommand2("AT+CBC", "OK", "ERROR", 2000);//Напряжение питания
    u = String(response);
//    u = u.substring(u.indexOf(',') + 1, u.lastIndexOf(','));//Уровень заряда %
//     Serial.print("u"); Serial.println(u);
    u = u.substring(u.lastIndexOf(',') + 1, u.lastIndexOf(',') + 5);//Напряжение
//     Serial.println(u);

    //***
    //Настройки канала передачи для приложений на основе IP
    if (sendATcommand2("AT+SAPBR=2,1", "+SAPBR: 1,1", "ERROR", 1000) != 1)
    {
//      sendATcommand2("AT+SAPBR=3,1,\"Contype\",\"GPRS\"", "OK", "ERROR", 1000); //Установить параметры соединения
//      sendATcommand2("AT+SAPBR=3,1,\"APN\",\"mts\"", "OK", "ERROR", 1000);      //Установить параметры соединения
//      sendATcommand2("AT+SAPBR=3,1,\"USER\",\"mts\"", "OK", "ERROR", 1000);     //Установить параметры соединения
//      sendATcommand2("AT+SAPBR=3,1,\"PWD\",\"mts\"", "OK", "ERROR", 1000);      //Установить параметры соединения
      sendATcommand2("AT+SAPBR=1,1", "OK", "ERROR", 1000);                      //Открыть соединение
//      sendATcommand2("AT+SAPBR=2,1", "OK", "ERROR", 1000);                      //Проверка соединения
    }
    
    /*
      //E-mail
      sendATcommand2("AT+EMAILCID=1", "OK", "ERROR", 1000);
      sendATcommand2("AT+EMAILTO=30", "OK", "ERROR", 1000);
      sendATcommand2("AT+EMAILSSL=1", "OK", "ERROR", 1000);

      sendATcommand2("AT+SMTPSRV=\"smtp.mail.ru\"", "OK", "ERROR", 1000);
      //sendATcommand2("AT+SMTPSRV=\"smtp.yandex.ru\"", "OK", "ERROR", 1000);

      sendATcommand2("AT+SMTPAUTH=1,\"andrey-co\",\"independence\"", "OK", "ERROR", 1000);
      sendATcommand2("AT+SMTPFROM=\"andrey-co@mail.ru\",\"andrey-co\"", "OK", "ERROR", 1000);
      //sendATcommand2("AT+SMTPAUTH=1,\"andrey_co@tut.by\",\"independence\"", "OK", "ERROR", 1000);
      //sendATcommand2("AT+SMTPFROM=\"andrey_co@tut.by\",\"andrey_co@tut.by\"", "OK", "ERROR", 1000);

      sendATcommand2("AT+SMTPSUB=\""+s+"\"", "OK", "ERROR", 1000);

      sendATcommand2("AT+SMTPRCPT=0,0,\"andrey_co@tut.by\",\"lll\"", "OK", "ERROR", 1000);
      //sendATcommand2("AT+SMTPRCPT=0,0,\"andrey-co@mail.ru\",\"lll\"", "OK", "ERROR", 1000);

      sendATcommand2("AT+SMTPBODY=19", "DOWNLOAD", "ERROR", 1000);

      sendATcommand2("12345678901234567890", "OK", "ERROR", 1000);
      sendATcommand2("AT+SMTPSEND", "OK", "ERROR", 1000);
    */

    /*
      //thingspeak
      HttpGET("http://api.thingspeak.com/update?api_key=XVI88LRGB4DZK3QO&field1="+ Stirng(signalPower) +
                                                                     "&field2="+s+
                                                                     "&field3="+u+
                                                                     "&field5="+mesures[0][10]+
                                                                     "&field6="+mesures[1][10]+
                                                                     "&field7="+ppm1c+
                                                                     "&field8="+ppm2c+
                                                                     "&status="+Time);

      ///AT+SAPBR=0,1 //Нужно ли??? Закрывать
    */
SendNarodmon();
  }
}


/*
  void HttpGET(String s)
  {
  sendATcommand2("AT+HTTPINIT", "OK", "ERROR", 1000);
  sendATcommand2("AT+HTTPPARA=\"CID\",1", "OK", "ERROR", 1000);
  sendATcommand2("AT+HTTPPARA=\"URL\",\""+s+"\"", "OK", "ERROR", 1000);
  sendATcommand2("AT+HTTPACTION=0", "+HTTPACTION:", "ERROR", 10000);
  //sendATcommand2("AT+HTTPREAD", "OK", "ERROR", 10000);//Чтение ответа
  sendATcommand2("AT+HTTPTERM", "OK", "ERROR", 1000);
  }
*/
