void SendNarodmon()
{
    //narodmon.ru
    //Если появляется сообщение "+PDP: DEACT", что означает, что gprs освобожден сетью, то пользователю необходимо выполнить команду "AT+CIPSHUT", чтобы контекст PDP вернулся в исходное состояние. 
//    if (sendATcommand2("AT+CIPSTATUS", "STATE: PDP DEACT", "STATE: TCP", 3000) == 1) sendATcommand2("AT+CIPSHUT", "SHUT OK", "ERROR", 1000);

    if (sendATcommand2("AT+CIPSTART=\"TCP\",\"narodmon.ru\",\"8283\"", "CONNECT OK", "CONNECT FAIL", 30000)==1)
    {
      sendATcommand2("AT+CIPSEND", ">", "ERROR", 10000);
      SIM800.print(F("#5f7a3c8b1d1e\n"));
      SIM800.print("#UPTIME#" + String((float)millis()/3600000) + "\n");//в часах
      SIM800.print("#T#" + String(mesures[0][10], 4) + "\n");
      SIM800.print("#T1#" + String(mesures[1][10], 4) + "\n");
      SIM800.print("#RELAY#" + String(!OnOff) + "\n");
      SIM800.print("#GSM#" + CSQ + "\n");
      SIM800.print("#U#" + u + "\n");
      SIM800.print(F("##"));
      sendATcommand2("\x1A", "SEND OK", "ERROR", 10000);
      //  sendATcommand2("#TEST230319TEST\n#U#"+s+"\n##\x1A", "SEND OK", "ERROR", 10000);
      //############Нужно обработать еще ответ от сервера.*************
      if (sendATcommand2("", "OK", "ERROR", 5000)==1) Serial.println(F("Сервер ответил ОК"));
      else {Serial.print(F("Сервер notOK ")); Serial.println (response);}
      if (strstr(response, "#RELAY=0") != NULL)
      {
        OnOff=true;//Выкл
        Auto=false;
        eeprom_update_byte(0, Auto);
      }
      if (strstr(response, "#RELAY=1") != NULL)
      {
        OnOff=false;//Вкл
        worklimit=millis();
        Auto=false;
        eeprom_update_byte(0, Auto);
      }
      sendATcommand2("AT+CIPCLOSE", "CLOSE OK", "ERROR", 10000);
    }
    //Ответ с ошибкой:
    //#SIM800 48 char:[AT+CIPSTART="TCP","narodmon.ru","8283"_0D_0D_0AERROR_0D_0A]#
    else
      //Если не "CONNECT OK"
      sendATcommand2("AT+CIPSHUT", "SHUT OK", "ERROR", 1000);//Разорвать все соединения и деактивировать интерфейс GPRS
}