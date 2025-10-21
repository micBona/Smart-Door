#include <SoftwareSerial.h>
#include "mbedtls/config.h"
#include <mbedtls/cipher.h>
#include "mbedtls/aes.h"
#include "mbedtls/md5.h"
#include "time.h"
#include <EEPROM.h> 
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#define TASK_1_BIT      (1<<0)
#define EEPROM_SIZE 128
#define SSerialRX        16  //Serial Receive pin 16
#define SSerialTX        17  //Serial Transmit pin
#define SSerialTxControl 18   //RS485 Direction control
#define RS485Transmit    HIGH
#define RS485Receive     LOW
#define PinLED           19
#define PinPort          21
#define Pin32            14
#define Pin16            27
#define Pin8            26
#define Pin4            25
#define Pin2            33
#define Pin1            32


int byteReceived;
int byteSend;
int gateId = 0; //ottenuto dinamicamente con il dip switch
int pin32Value = 0;
int pin16Value = 0;
int pin8Value = 0;
int pin4Value = 0;
int pin2Value = 0;
int pin1Value = 0;

//const char* ssid = "Raspberry_Network";
//const char* password = "Password_RPi";
//const char* mqtt_server = "192.168.5.1";
//char MasterID [13] = {0};

BaseType_t xHigherPriorityTaskWoken = pdFALSE;
EventGroupHandle_t eg;

WiFiClient espClient;
PubSubClient client(espClient);
long lastMsg = 0;

unsigned char key[33] = "12B791FC264C39CD317BF3C018FCE5B2";
unsigned char iv[17] = "qwertzuiopasdfgh";

//unsigned char pass[33] = "asdfghjklqwertzuasdfghjklqwertzu";
unsigned char pass[33] = "12B791FC264C39CD317BF3C018FCE5B2"; //Default_Password
unsigned char iv_pass[17] = "qwertzuiopasdfgh";

unsigned char decipheredTextOutput[1024];
unsigned char cipheredTextOutput[1024];

byte macAddressStation[6];
char macAddressStr[13];//18

//StaticJsonDocument<96> doc;

bool setup_wifi() {
  bool activateWiFi = true;
  delay(10);
  // We start by connecting to a WiFi network
  //Serial.println();
  //Serial.print("Connecting to ");
  //Serial.println(ssid);
  
  int len_ssid_wifi = (int)EEPROM.read(45);
  int len_pass_wifi = (int)EEPROM.read(66);
  int len_mqtt_broker = (int)EEPROM.read(87);
  
  if(len_ssid_wifi == 255 || len_ssid_wifi == 0 || len_pass_wifi == 255 || len_pass_wifi == 0 || len_mqtt_broker == 255 || len_mqtt_broker == 0){
    activateWiFi = false;
  }else{
    char ssid_wifi[len_ssid_wifi + 1];
    ssid_wifi[len_ssid_wifi] = '\0';
    int addr = 46;
    for(int i = 0; i < len_ssid_wifi; i++){
      ssid_wifi[i] = (char)EEPROM.read(addr);
      addr = addr + 1;
    }
    Serial.println(ssid_wifi);
  
    char password_wifi[len_pass_wifi + 1];
    password_wifi[len_pass_wifi] = '\0';
    addr = 67;
    for(int i = 0; i < len_pass_wifi; i++){
      password_wifi[i] = (char)EEPROM.read(addr);
      addr = addr + 1;
    }
    Serial.println(password_wifi);
    
    WiFi.begin(ssid_wifi, password_wifi);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
  
    Serial.println("");
    Serial.println("WiFi connected");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());
  }
  return activateWiFi;
}

void callback(char* topic, byte* message, unsigned int length) {
  Serial.print("Message arrived on topic: ");
  Serial.print(topic);
  Serial.print(". Message: ");
  
  char ID_Master[13];
  ID_Master[12] = '\0';
  if(EEPROM.read(0) != 1){
    for(int i = 0; i < 12; i++){
      ID_Master[i] = '0';
    }
  }else{
    int addr = 33;
    for (int i = 0; i < 12; i++){
      ID_Master[i] = (char)EEPROM.read(addr);
      addr = addr + 1;
    }
  }
  
  String messageTemp;
  for (int i = 0; i < length; i++) {
    Serial.print((char)message[i]);
    messageTemp += (char)message[i];
  }
  Serial.println();
  /*
  if (String(topic) == String(ID_Master) + '_' + String(gateId) + "/output") {
    Serial.print("OPEN DOOR\n");
    if(messageTemp == "open"){
      digitalWrite(PinPort, HIGH);
      delay(2500);
      digitalWrite(PinPort, LOW);
    }
  }
  */
  if (String(topic) == String("esp32/open")) {
    Serial.print("REMOTE OPENING\n");
    if(messageTemp == String(ID_Master) + '_' + String(gateId)){
      Serial.print("OPEN DOOR\n");
      digitalWrite(PinPort, HIGH);
      delay(2500);
      digitalWrite(PinPort, LOW);
    }
  }
}

void reconnect() {
  // Loop until we're reconnected
  char ID_Master[13];
  ID_Master[12] = '\0';
  if(EEPROM.read(0) != 1){
    for(int i = 0; i < 12; i++){
      ID_Master[i] = '0';
    }
  }else{
    int addr = 33;
    for (int i = 0; i < 12; i++){
      ID_Master[i] = (char)EEPROM.read(addr);
      addr = addr + 1;
    }
  }
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect(macAddressStr)) {
      Serial.println("connected");
      // Subscribe
      //String message_to_send = String(MasterID) + '_' + String(gateId) + String("/output");
      //String message_to_send = String(ID_Master) + '_' + String(gateId) + String("/output");
      String message_to_send ("esp32/open");
      char stringToSend [message_to_send.length() + 1];
      message_to_send.toCharArray(stringToSend,message_to_send.length() + 1);
      client.subscribe(stringToSend);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      vTaskDelay(5000);
    }
  }
}

bool compareDate(int year_f,int mont,int day,int hour,int minute,int seconds){
  struct tm tm1,tm2;
  tm1.tm_year = year_f - 1900;   // Set date
  tm1.tm_mon = mont-1;
  tm1.tm_mday = day;
  tm1.tm_hour = hour;      // Set time
  tm1.tm_min = minute;
  tm1.tm_sec = seconds;
  tm1.tm_isdst = 1;

  if(!getLocalTime(&tm2)){
    Serial.println("Failed to obtain time 1");
    return false;
  }
  
  Serial.println(&tm2, "%A, %B %d %Y %H:%M:%S zone %Z %z ");
  time_t t1 = mktime(&tm1);
  time_t t2 = mktime(&tm2);
  int result = abs(t1-t2);
  //Serial.printf("Setting time: %s", asctime(&tm1));
  //Serial.printf("Setting time: %s", asctime(&tm2));
  //Serial.printf("Difference: %i",result);
  if(result <= 240){
    return true;
  }else{
    return false;
  }
}

void printLocalTime(){
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time 1");
    return;
  }
  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S zone %Z %z ");
  /*
  Serial.println(timeinfo.tm_year);
  Serial.println(timeinfo.tm_mon);
  Serial.println(timeinfo.tm_mday);
  Serial.println(timeinfo.tm_hour);
  Serial.println(timeinfo.tm_min);
  */
}

void setTimezone(String timezone){
  Serial.printf("Setting Timezone to %s\n",timezone.c_str());
  setenv("TZ",timezone.c_str(),1);  //  Now adjust the TZ.  Clock settings are adjusted to show the new local time
  tzset();
}

void setTime(int yr, int month, int mday, int wday, int hr, int minute, int sec, int isDst){
  struct tm tm;

  tm.tm_year = yr - 1900;   // Set date
  tm.tm_mon = month-1;
  tm.tm_mday = mday;
  tm.tm_hour = hr;      // Set time
  tm.tm_min = minute;
  tm.tm_sec = sec;
  tm.tm_isdst = isDst;  // 1 or 0
  time_t t = mktime(&tm);
  Serial.printf("Setting time: %s", asctime(&tm));
  struct timeval now = { .tv_sec = t };
  settimeofday(&now, NULL);
}

int decrypt_cbc(unsigned char * key, unsigned char * iv, char aa[], unsigned char * output){

    size_t olen;
    size_t total_len = 0;

    mbedtls_cipher_context_t ctx;
    mbedtls_cipher_init(&ctx);
    
    mbedtls_cipher_setup(&ctx,
                         mbedtls_cipher_info_from_values(MBEDTLS_CIPHER_ID_AES, 256,
                                                         MBEDTLS_MODE_CBC));
    mbedtls_cipher_set_padding_mode(&ctx, MBEDTLS_PADDING_PKCS7);
    mbedtls_cipher_setkey(&ctx, key, 256, MBEDTLS_DECRYPT);
    mbedtls_cipher_set_iv(&ctx, iv, 16);
    mbedtls_cipher_reset(&ctx);

    int str_len = strlen(aa);
    int intArrayOutput[str_len];
    int lunghezza = (int) ((float) str_len /2);
    unsigned char cipherTextOutputFinal[lunghezza + 1];
    cipherTextOutputFinal[lunghezza] = '\0';
    
    for(int i=0;i<str_len;i++){
      intArrayOutput[i] = (int)aa[i];
    }
    
    for (int i = 0; i < str_len; i++){
      if(intArrayOutput[i] >=48 && intArrayOutput[i] <= 57){
        intArrayOutput[i] = intArrayOutput[i] - 48;
      }
      else if(intArrayOutput[i] >= 65 && intArrayOutput[i] <= 70){
        intArrayOutput[i] = intArrayOutput[i] - 55;
      }
      else if(intArrayOutput[i] >= 97 && intArrayOutput[i] <= 102){
        intArrayOutput[i] = intArrayOutput[i] - 87;
      }
      else{
        Serial.print("\nERROR\n");
      }
    }
    //OTTENIMENTO VALORE HEX FINALE
    
    for(int i = 0; i < lunghezza; i++){
      cipherTextOutputFinal[i] = ((intArrayOutput[i * 2] << 4) | intArrayOutput[(i * 2) + 1]); 
      //Serial.println((int)cipherTextOutputFinal[i]);
    }
    
    for (int offset = 0; offset < sizeof(cipherTextOutputFinal) - 1; offset += mbedtls_cipher_get_block_size(&ctx)) {
        //Serial.println(offset);
        int ilen = ((unsigned int) (sizeof(cipherTextOutputFinal) - 1 - offset) > mbedtls_cipher_get_block_size(&ctx)) ?
                   mbedtls_cipher_get_block_size(&ctx) : (unsigned int) (sizeof(cipherTextOutputFinal) - 1 - offset);
        char sub[100];

        //strncpy (sub, cipherTextOutputFinal + offset, ilen);
        memcpy(sub, cipherTextOutputFinal + offset, ilen);
        unsigned char *sub2 = (unsigned char *) (sub);
        mbedtls_cipher_update(&ctx, sub2, ilen, output + total_len, &olen);
        total_len += olen;
    }
    mbedtls_cipher_finish(&ctx, output + total_len, &olen);
    total_len += olen;
    //Serial.println(total_len);
    if(total_len < 1000){
      //Serial.println("\nDECIPHERED\n");
      for (int i = 0; i < total_len; i++)
          //Serial.printf("%02X", output[i]);
      mbedtls_cipher_free(&ctx);
      return total_len;
    }
    else{
      mbedtls_cipher_free(&ctx);
      return 0;
    }
}

int encrypt_cbc(unsigned char * key, unsigned char * iv, char aa[], unsigned char * output){
    
    size_t olen;
    size_t total_len = 0;

    mbedtls_cipher_context_t ctx;
    mbedtls_cipher_init(&ctx);
    mbedtls_cipher_setup(&ctx,
                         mbedtls_cipher_info_from_values(MBEDTLS_CIPHER_ID_AES, 256,
                                                         MBEDTLS_MODE_CBC));

    mbedtls_cipher_setkey(&ctx, key, 256, MBEDTLS_ENCRYPT);
    mbedtls_cipher_set_iv(&ctx, iv, 16);
    mbedtls_cipher_reset(&ctx);
    
    for (int offset = 0; offset < strlen(aa); offset += mbedtls_cipher_get_block_size(&ctx)) {
        int ilen = ((unsigned int) strlen(aa) - offset > mbedtls_cipher_get_block_size(&ctx)) ?
                   mbedtls_cipher_get_block_size(&ctx) : (unsigned int) (strlen(aa) - offset);

        char sub[100];
        strncpy (sub, aa + offset, ilen);
        unsigned char *sub2 = (unsigned char *) (sub);
        mbedtls_cipher_update(&ctx, sub2, ilen, output + total_len, &olen);
        total_len += olen;
    }
    mbedtls_cipher_finish(&ctx, output + total_len, &olen);
    total_len += olen;
    for (int i = 0; i < total_len; i++)
        //Serial.printf("%02X", output[i]);
    mbedtls_cipher_free(&ctx);
    return total_len;
}

bool checkPassword(){
  byte readValue = 0;
  int addr = 1;
  for(int i = 0; i <32; i++){
    //Serial.printf("%c\n",(char)EEPROM.read(addr));
    readValue = readValue | EEPROM.read(addr);
    addr += 1; 
  }
  //Serial.println("RESULT");
  //Serial.println(readValue);
  if(readValue == 0 || readValue == 255){
    return false; 
  }
  else{
    return true;
  }
}

void setPassword(){
  int addr = 1;
  for(int i = 0; i <32; i++){
    //Serial.println(EEPROM.read(addr));
    pass[i] = (unsigned char) EEPROM.read(addr);
    addr += 1; 
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(250000,SERIAL_8N1,SSerialRX,SSerialTX);
  EEPROM.begin(EEPROM_SIZE);

  WiFi.macAddress(macAddressStation);
  sprintf(macAddressStr, "%02X%02X%02X%02X%02X%02X",macAddressStation[0],macAddressStation[1],macAddressStation[2],macAddressStation[3],macAddressStation[4],macAddressStation[5]);
  Serial.println("MAC ADDRESS:  ");
  macAddressStr[12] = '\0';
  Serial.println(macAddressStr);
  
  eg = xEventGroupCreate();
  
  if(checkPassword() == true){
    setPassword();
  }

  Serial.printf("Access PASSWORD: \n");
  for(int i = 0; i < 33; i++){
    Serial.printf("%c",(char)pass[i]);
  }
 
  Serial.println();
  
  pinMode(Pin32,INPUT);
  int pin32Value = digitalRead(Pin32);
  
  pinMode(Pin16,INPUT);
  int pin16Value = digitalRead(Pin16);
  
  pinMode(Pin8,INPUT);
  int pin8Value = digitalRead(Pin8);
  
  pinMode(Pin4,INPUT);
  int pin4Value = digitalRead(Pin4);
  
  pinMode(Pin2,INPUT);
  int pin2Value = digitalRead(Pin2);
  
  pinMode(Pin1,INPUT);
  int pin1Value = digitalRead(Pin1);
  
  gateId = pin32Value * 32 + pin16Value * 16 + pin8Value * 8 + pin4Value * 4 + pin2Value * 2 + pin1Value * 1;
  Serial.println("GATE ID: ");
  Serial.println(gateId);

  //setup_wifi();
  //client.setServer(mqtt_server, 1883);
  //client.setCallback(callback);
  
  pinMode(PinLED, OUTPUT);
  digitalWrite(PinLED, LOW); 
  pinMode(PinPort, OUTPUT);
  digitalWrite(PinPort, LOW);
  pinMode(SSerialTxControl, OUTPUT);
  
  digitalWrite(SSerialTxControl, RS485Receive);  // Init Transceiver 
  
  xTaskCreate(
    MQTT_Task,
    "MQTT_Task",
    10240,
    NULL,
    1,
    NULL);

  xTaskCreate(
    WiFi_Task,
    "WiFi_Task",
    10240,
    NULL,
    2,
    NULL);
    
   
}

String dataReceived; 
void loop() {
  if (Serial2.available())  //Look for data from other Arduino
   {
    //dataReceived = Serial2.readString();
    dataReceived = Serial2.readStringUntil('\0');
    //Serial.println("Data received "); //THIS
    Serial.println(dataReceived); //THIS
    Serial.println(dataReceived.length());
    delay(10);
    //NEW PART START
    char incomingMessage [dataReceived.length() + 1];
    dataReceived.toCharArray(incomingMessage,dataReceived.length() + 1); 
    int len_de = decrypt_cbc(pass,iv_pass,incomingMessage,decipheredTextOutput);
    Serial.println("LUNGHEZZA: ");
    Serial.println(len_de);
    if(len_de > 3){
      if(((int)(decipheredTextOutput[0])) == 83 && ((int)(decipheredTextOutput[1])) == 83){
        int len_message = ((int)(decipheredTextOutput[2])) - 33;
        EEPROM.write(45,len_message);
        char ssid_slave[len_message + 1];
        ssid_slave[len_message] = '\0';
        int addr = 46;
        for(int i = 0; i < len_message; i++){
          ssid_slave[i] = (char)decipheredTextOutput[i + 3];
          EEPROM.write(addr,ssid_slave[i]);
          addr = addr + 1;
        }
        EEPROM.commit();
        Serial.println(ssid_slave);
      }
      else if(((int)(decipheredTextOutput[0])) == 80 && ((int)(decipheredTextOutput[1])) == 65){
        int len_message = ((int)(decipheredTextOutput[2])) - 33;
        EEPROM.write(66,len_message);
        char pass_wifi_slave[len_message + 1];
        pass_wifi_slave[len_message] = '\0';
        int addr = 67;
        for(int i = 0; i < len_message; i++){
          pass_wifi_slave[i] = (char)decipheredTextOutput[i + 3];
          EEPROM.write(addr,pass_wifi_slave[i]);
          addr = addr + 1;
        }
        EEPROM.commit();
        Serial.println(pass_wifi_slave);
      }
      else if(((int)(decipheredTextOutput[0])) == 66 && ((int)(decipheredTextOutput[1])) == 82){
        int len_message = ((int)(decipheredTextOutput[2])) -  33;
        EEPROM.write(87,len_message);
        char broker_mqtt[len_message + 1];
        broker_mqtt[len_message] = '\0';
        int addr = 88;
        for(int i = 0; i < len_message; i++){
          broker_mqtt[i] = (char)decipheredTextOutput[i + 3];
          EEPROM.write(addr,broker_mqtt[i]);
          addr = addr + 1;
        }
        EEPROM.commit();
        Serial.println(broker_mqtt);
      }
      else if(((int)(decipheredTextOutput[0])) == 69 && ((int)(decipheredTextOutput[1])) == 78 && ((int)(decipheredTextOutput[2])) == 68 && ((int)(decipheredTextOutput[3])) == 67){
        Serial.println("END CONFIGURATION");
        char MasterID[13];
        MasterID[12] = '\0';
        int addr = 33;
        for(int i = 0;i < 12;i++){
          MasterID[i] = (char)decipheredTextOutput[4 + i];
          EEPROM.write(addr, MasterID[i]); 
          addr = addr + 1;
        }
        EEPROM.write(0,1);
        EEPROM.commit();   
        Serial.println("MASTER ID:");
        Serial.println(MasterID);
        delay(500);
        Serial.println("restart");
        ESP.restart();
      }
      else if(((int)(decipheredTextOutput[0])) == 85 && ((int)(decipheredTextOutput[1])) == 80 && len_de == 14){
        Serial.println("UPDATE DATE AND HOUR");
        int year_h = ((int)(decipheredTextOutput[2])) - 33;
        int year_l = ((int)(decipheredTextOutput[3])) - 33;
        int year_off = ((int)(decipheredTextOutput[4])) - 33;
        int year_f = (year_h * 100) + year_l + year_off;
        int mont = (((int)(decipheredTextOutput[6])) - 33);
        int day = ((int)(decipheredTextOutput[8])) - 33;
        int wday = ((int)(decipheredTextOutput[9])) - 33;
        int hour = ((int)(decipheredTextOutput[10])) - 33;
        int minute = ((int)(decipheredTextOutput[12])) - 33;
        int seconds = ((int)(decipheredTextOutput[13])) - 33;
        setTimezone("CET-1CEST,M3.5.0,M10.5.0/3");
        setTime(year_f,mont,day,wday,hour,minute,seconds,1); 
        printLocalTime();
        
     }
     else if(((int)decipheredTextOutput[20]) == 79 && ((int)decipheredTextOutput[21]) == 80 && ((int)decipheredTextOutput[22]) == 69 && ((int)decipheredTextOutput[23]) == 78 && len_de == 24){
        //Serial.println("MESSAGGIO APERTURA!");
        int year_h = ((int)(decipheredTextOutput[0])) - 33;
        int year_l = ((int)(decipheredTextOutput[1])) - 33;
        int year_off = ((int)(decipheredTextOutput[2])) - 33;
        int year_f = (year_h * 100) + year_l + year_off;
        int mont = (((int)(decipheredTextOutput[3])) - 33);
        int day = ((int)(decipheredTextOutput[4])) - 33;
        int hour = ((int)(decipheredTextOutput[5])) - 33;
        int minute = ((int)(decipheredTextOutput[6])) - 33;
        int seconds = ((int)(decipheredTextOutput[7])) - 33;        
        if(compareDate(year_f,mont,day,hour,minute,seconds)){
           //Serial.println("TIMESTAMP VERIFICATO");
           bool verificatedId = true;
           int gate16 = ((int)(decipheredTextOutput[8])) - 33;
           int gate712 = ((int)(decipheredTextOutput[9])) - 33;
           int gate1318 = ((int)(decipheredTextOutput[10])) - 33;
           int gate1924 = ((int)(decipheredTextOutput[11])) - 33;
           int gate2530 = ((int)(decipheredTextOutput[12])) - 33;
           int gate3136 = ((int)(decipheredTextOutput[13])) - 33;
           int gate3742 = ((int)(decipheredTextOutput[14])) - 33;
           int gate4348 = ((int)(decipheredTextOutput[15])) - 33;
           int gate4954 = ((int)(decipheredTextOutput[16])) - 33;   
           int idPerson_h = ((int)(decipheredTextOutput[17])) - 33; 
           int idPerson_m = ((int)(decipheredTextOutput[18])) - 33; 
           int idPerson_l = ((int)(decipheredTextOutput[19])) - 33;  
           int identifier = (idPerson_h << 12) | (idPerson_m << 6) | (idPerson_l);       
           if(0 < gateId && gateId < 7){
             //Serial.println(gate16);
             if(((gate16 >> (gateId - 1)) & 1) == 0){           
               verificatedId = false;
             }
           }
           else if(6 < gateId && gateId < 13){ 
             //Serial.println(gate712);
             if(((gate712  >> (gateId - 7)) & 1) == 0){           
               verificatedId = false;
             }
           }
           else if (12 < gateId && gateId < 19){   
             //Serial.println(gate1318);                 
             if(((gate1318  >> (gateId - 13)) & 1) == 0){           
               verificatedId = false;
             }
           }
           else if (18 < gateId && gateId < 25){     
             //Serial.println(gate1924);                        
             if(((gate1924  >> (gateId - 19)) & 1) == 0){        
               verificatedId = false;
             }                            
           }
           else if (24 < gateId && gateId < 31){ 
             //Serial.println(gate2530);                      
             if(((gate2530  >> (gateId - 25)) & 1) == 0){    
               verificatedId = false;
             }                             
           }
           else if (30 < gateId && gateId < 37){    
             //Serial.println(gate3136);                
             if(((gate3136  >> (gateId - 31)) & 1) == 0){     
               verificatedId = false;
             }  
           }
           else if (36 < gateId && gateId < 43){  
             //Serial.println(gate3742);                 
             if(((gate3742  >> (gateId - 37)) & 1) == 0){    
               verificatedId = false;
             } 
           }
           else if (42 < gateId && gateId < 49){         
             //Serial.println(gate4348);          
             if(((gate4348  >> (gateId - 43)) & 1) == 0){ 
               verificatedId = false;
             } 
           }
           else if (48 < gateId && gateId < 55){    
             //Serial.println(gate4954);                     
             if(((gate4954  >> (gateId - 49)) & 1) == 0){ 
               verificatedId = false;
             } 
           }
           
           if(verificatedId == false){
            if((gate16 | gate712 | gate1318 | gate1924 | gate2530 | gate3136 | gate3742 | gate4348 | gate4954) == 0){
              verificatedId = true;
            }
           }
           //else if((gate16 | gate712 | gate1318 | gate1924 | gate2530 | gate3136 | gate3742 | gate4348 | gate4954) == 0){
           //  verificatedId = true;
           //}
           if(verificatedId == true){
            //Serial.println("ID VERIFICATO");

            //Serial.println("APERTURA PORTA");
            digitalWrite(PinPort, HIGH);
            delay(4000);
            digitalWrite(PinPort, LOW);
            //CON ACK START
            /*
            char reply[4];
            reply[0] = 'A';
            reply[1] = 'C';
            reply[2] = 'K';
            reply[3] = '\0';
            String reply_str = String(reply);
            Serial.println("SENDING ACK");
            digitalWrite(SSerialTxControl, RS485Transmit);
            
            delay(100);
            Serial2.print(reply_str);
            delay(10);
            digitalWrite(SSerialTxControl, RS485Receive);
            delay(10);
            */
            //CON ACK END
            char ID_Master[13];
            ID_Master[12] = '\0';
            if(EEPROM.read(0) != 1){
              for(int i = 0; i < 12; i++){
                ID_Master[i] = '0';
              }
            }else{
              int addr = 33;
              for (int i = 0; i < 12; i++){
                ID_Master[i] = (char)EEPROM.read(addr);
                addr = addr + 1;
              }
            }
            /*
            String topic = String("esp32/") + String(ID_Master) + '_' + String(gateId);
            char topic_char [topic.length() + 1];
            topic.toCharArray(topic_char,topic.length() + 1); 
            char ingresso[22];
            ingresso[21] = '\0';
            sprintf(ingresso,"%04d-%02d-%02dT%02d:%02d-%04d",year_f,mont,day,hour,minute,identifier);
            //char stringToSend[] = "MASTER_ID + " + gateId;
            client.publish(topic_char, ingresso);
            */
            
            String topic ("esp32/output");
            char topic_char [topic.length() + 1];
            topic.toCharArray(topic_char,topic.length() + 1); 

            String slaveID = String(ID_Master) + '_' + String(gateId);
            char slaveID_char [slaveID.length() + 1];
            slaveID.toCharArray(slaveID_char,slaveID.length() + 1); 
            
            char ingresso[22];
            ingresso[21] = '\0';
            sprintf(ingresso,"%04d-%02d-%02dT%02d:%02d-%04d",year_f,mont,day,hour,minute,identifier);
            Serial.println(ingresso);
            char output[100];
            StaticJsonDocument<96> doc;
            doc["id"] = slaveID_char;
            doc["access"] = ingresso;
            serializeJson(doc, output);
            
            client.publish(topic_char, output);
            
          } 
          //Serial.println("CONTROLLO ID FALLITO");
        }
        //Serial.println("CONTROLLO TIMESTAMP FALLITO");
      }
      else if(((int)(decipheredTextOutput[0])) == 81 && ((int)(decipheredTextOutput[1])) == 82){
        Serial.println("UPDATE QR PASSWORD");
        int len = len_de - 2;
        //Serial.println("LUNGHEZZA: ");
        //Serial.println(len);
        char original_pass [len + 1];
        original_pass[len] = '\0';
        for(int i = 0; i < len; i++){
           original_pass[i] = (char)decipheredTextOutput[i + 2];
        }
        Serial.println(original_pass);
        
        unsigned char encrypt[len + 1];
        encrypt[len] = '\0';
        Serial.println("first part");
        
        for(int i = 0; i < len; i++){
          encrypt[i] = (unsigned char)original_pass[i];
        }

        Serial.println("MD5  encryption");
        mbedtls_md5_context md5_ctx;
        unsigned char decrypt[16];
        mbedtls_md5_init(&md5_ctx);
        mbedtls_md5_starts(&md5_ctx);
        mbedtls_md5_update(&md5_ctx, encrypt, strlen((char *)encrypt));
        mbedtls_md5_finish(&md5_ctx, decrypt);
        printf("MD5 Before encryption : [%s]\n", encrypt);
        char qr_password[33];
        qr_password[32] = '\0';
        for(int i = 0; i < 16; i++)
        {
          sprintf(qr_password + (i*2),"%02X",decrypt[i]);
        }
        Serial.println(qr_password);
        mbedtls_md5_free(&md5_ctx);
        int addr = 1;
        for(int j = 0; j < 32; j++){
          EEPROM.write(addr,qr_password[j]);
          addr = addr + 1;
        }
        EEPROM.commit();    
        
      }
    }
    //NEW PART END
  }
  delay(100);     
}

void MQTT_Task(void * parameter){
  EventBits_t xbit = xEventGroupWaitBits(eg, TASK_1_BIT, pdTRUE, pdTRUE, portMAX_DELAY);
  int len_mqtt_broker = (int)EEPROM.read(87);
  char mqtt_broker[len_mqtt_broker + 1];
  mqtt_broker[len_mqtt_broker] = '\0';
  int addr = 88;
  for (int i = 0; i < len_mqtt_broker; i++){
    mqtt_broker[i] = (char)EEPROM.read(addr);
    addr = addr + 1;
  }
  Serial.println(mqtt_broker); 
  char ID_Master[13];
  ID_Master[12] = '\0';
  if(EEPROM.read(0) != 1){
    for(int i = 0; i < 12; i++){
      ID_Master[i] = '0';
    }
  }else{
    int addr = 33;
    for (int i = 0; i < 12; i++){
      ID_Master[i] = (char)EEPROM.read(addr);
      addr = addr + 1;
    }
  }
  Serial.println(ID_Master);
  client.setServer(mqtt_broker, 1883);
  client.setCallback(callback);
  while(true){
    if (!client.connected()) {
      reconnect();
    }
    client.loop();
    long now = millis();
    if (now - lastMsg > 30000) {
      lastMsg = now;
      String message_to_send = String(ID_Master) + '_' + String(gateId);
      char stringToSend [message_to_send.length() + 1];
      message_to_send.toCharArray(stringToSend,message_to_send.length() + 1); 
      //char stringToSend[] = "MASTER_ID + " + gateId;
      client.publish("esp32/identity", stringToSend);
    }
    vTaskDelay(200);
  }
  vTaskDelete(NULL);
}

void WiFi_Task(void * parameter){
  bool result = setup_wifi();
  if(result == true){
    //attivo mqtt task
    xEventGroupSetBitsFromISR(eg,TASK_1_BIT, &xHigherPriorityTaskWoken); 
  }
  unsigned long previousMillis = 0;
  unsigned long interval = 30000;
  while(result){
    unsigned long currentMillis = millis();
    // if WiFi is down, try reconnecting every CHECK_WIFI_TIME seconds
    if ((WiFi.status() != WL_CONNECTED) && (currentMillis - previousMillis >=interval)) {
      Serial.print(millis());
      Serial.println("Reconnecting to WiFi...");
      WiFi.disconnect();
      WiFi.reconnect();
      previousMillis = currentMillis;
    }
    vTaskDelay(200);
  }
  vTaskDelete(NULL);
}
