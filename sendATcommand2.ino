int8_t sendATcommand2(String ATcommand, const char* expected_answer1, const char* expected_answer2, unsigned int timeout)
{
  unsigned long previous;
  uint8_t answer = 0;
  uint8_t x = 0;
  memset(response, '\0', lenbuf);
  delay(100);
//Serial.print("=#");Serial.println(ATcommand);
  if (ATcommand!="")
  // (ATcommand.startsWith("AT")) //С этим условием работало нестабильно... почему-то...
  {
    while (SIM800.available())
    {
      SIM800.read();    // Clean the input buffer
      delay(10);
    }
Serial.print("==");Serial.println(ATcommand);
    SIM800.println(ATcommand);    // Send the AT command
  }
  previous = millis();

  tout = millis();
  do
  {
    do
    {
      if (SIM800.available())
      {
        tout = millis();
        response[x++] = SIM800.read();
//??        if (response[x - 1] == 0) x--; //игнор нулевого символа (баг SIM800L??? при первой AT-команде)
      }
    }
    while ((millis() - tout) < 10 && x != lenbuf);
    if (strstr(response, expected_answer1) != NULL) // check if the desired answer 1  is in the response of the module
    {
      answer = 1;
    }
    else if (strstr(response, expected_answer2) != NULL) // check if the desired answer 2 is in the response of the module
    {
      answer = 2;
    }
    yield();
  }
  while (answer == 0 && (millis() - previous) < timeout && x != lenbuf);

//  for (uint8_t i=0;i<x;i++) {Serial.print(response[i],HEX); Serial.print('*');} Serial.println();
  //  Serial.println("resp after Send");
  //Serial.println("resp after Send: "+ATcommand);
//  Serial.println(response);

    Serial.print(F("#SIM800 ")); Serial.print(x); Serial.print(F(" char:["));
    for (uint8_t i=0;i<x;i++)
    {
      if (response[i]<32 || (response[i]>126 && response[i]<192)) {
        Serial.print(response[i] < 0x10 ? "_0" : "_"); Serial.print((unsigned char)response[i], HEX);
//        Serial.print('_'); Serial.print((unsigned char)response[i],HEX);
      }
      else Serial.print(response[i]);
    }
    Serial.println(F("]#"));
    Serial.println();

  
  return answer;
}
