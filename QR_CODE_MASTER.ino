#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include "ESP32QRCodeReader.h"
#include "mbedtls/config.h"
#include <mbedtls/cipher.h>
#include "mbedtls/aes.h"
#include "mbedtls/md5.h"
#include <iostream>
#include <cstring>
#include "WiFi.h"
//#include "BluetoothSerial.h"
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include "freertos/event_groups.h"
#include <EEPROM.h> 
#include <stdlib.h>
#include <sqlite3.h>
#include <SPI.h>
#include <FS.h>
//#include "SD_MMC.h"
#include <Wire.h>
#include "soc/efuse_reg.h"
#include "esp_efuse.h" // for programming eFuse.
#include "RTClib.h"
//#include "BLEDevice.h"
//#include "BLEUtils.h"
//#include "BLEServer.h"
//#include "BLEBeacon.h"
//#include <NimBLEDevice.h>
//struct QRCodeData qrCodeData;
ESP32QRCodeReader reader(CAMERA_MODEL_AI_THINKER);
#define TASK_1_BIT      (1<<0)
#define EEPROM_SIZE 96
#define RS485Transmit    HIGH
#define RS485Receive     LOW
#define I2C_SDA 13
#define I2C_SCL 12

/*
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif
*/
//struct QRCodeData qrCodeData;
AsyncWebServer server(80);
int boot_start = 0;

RTC_DS3231 rtc;
BaseType_t xHigherPriorityTaskWoken = pdFALSE;
EventGroupHandle_t eg;

String inputMessage1;
String inputMessage2;
String inputMessage3;
String inputMessage4;
String inputMessage5;
String inputMessage6;

//pin 4,12,13 can be used as general gpio, but must be initialized after the SD_MMC (in setup)

byte macAddressStation[6];
char macAddressStr[13];//18
const int rs485En = 4; //4,12 for enabling Tx or Rx in RS485 communication
//const int sclPin = 12; //12,4
//const int sdaPin = 13; //13
const int BLPin = 33;

bool alreadyOpened = false;
int timesTrick = 0;
bool resourceBusy = false;

//BluetoothSerial SerialBT;
String message = "";
char incomingChar;
int RTCTimeUpdate;
int YearS, MonthS, DayS, HourS, MinuteS, YearF, MonthF, DayF, HourF, MinuteF, accessHourS, accessMinuteS, accessHourF, accessMinuteF, DayMessage,D,T,W,H,M; 
char daysOfTheWeek[7][12] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
char monday,tuesday,wednesday,thrusday,friday,saturday,sunday;
int monthArray[] = {31,28,31,30,31,30,31,31,30,31,30,31};
int dbAccessCnt = 0;

int gateId = 0; //needs to be saved in EEPROM

unsigned char key[33] = "12B791FC264C39CD317BF3C018FCE5B2";
unsigned char iv[17] = "qwertzuiopasdfgh";

unsigned char pass[33] = "12B791FC264C39CD317BF3C018FCE5B2"; //Default_Password
unsigned char iv_pass[17] = "qwertzuiopasdfgh";

unsigned char cipheredTextOutput[1024];
unsigned char decipheredTextOutput[1024];
int total_len = 0;

//const char* ssid = "Test_ESP32";
//const char* password = "12345678";
const char* PARAM_INPUT_1 = "input1";
const char* PARAM_INPUT_2 = "input2";
const char* PARAM_INPUT_3 = "input3";
const char* PARAM_INPUT_4 = "input4";
const char* PARAM_INPUT_5 = "input5";
const char* PARAM_INPUT_6 = "input6";


// ------------------------------------------------------------------------------------------------
//#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
//static NimBLEUUID dataUuid(SERVICE_UUID);
//static NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
//static uint32_t count = 0;
// ------------------------------------------------------------------------------------------------

/*
void setBeacon() {

  BLEBeacon oBeacon = BLEBeacon();
  oBeacon.setManufacturerId(0x4C00); // fake Apple 0x004C LSB (ENDIAN_CHANGE_U16!)
  oBeacon.setProximityUUID(BLEUUID(BEACON_UUID));
  oBeacon.setMajor((1 & 0xFFFF0000) >> 16);
  oBeacon.setMinor(1 & 0xFFFF);
  BLEAdvertisementData oAdvertisementData = BLEAdvertisementData();
  BLEAdvertisementData oScanResponseData = BLEAdvertisementData();

  oAdvertisementData.setFlags(0x04); // BR_EDR_NOT_SUPPORTED 0x04

  std::string strServiceData = "";

  strServiceData += (char)26;     // Len
  strServiceData += (char)0xFF;   // Type
  strServiceData += oBeacon.getData();
  oAdvertisementData.addData(strServiceData);

  pAdvertising->setAdvertisementData(oAdvertisementData);
  pAdvertising->setScanResponseData(oScanResponseData);
}

void stopBeacon(){
  pAdvertising->stop();
  BLEDevice::deinit(true);
}
*/
int dayofweek(int d, int m, int y)
{
    static int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    y -= m < 3;
    return ( y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
}

int detection_L_S_hour (int mont, int day, int wday, int hour){
  int result = 0;
  if((mont + 1) == 11 || (mont + 1) == 12 || (mont + 1) == 1 || (mont + 1) == 2){
    result = 0;
  } 
   else if((mont + 1) == 4 || (mont + 1) == 5 || (mont + 1) == 6 || (mont + 1) == 7 || (mont + 1) == 8 || (mont + 1) == 9){
     result = 1;
   }
   else if((mont + 1) == 3){
     switch(day){
       case 25: 
         if(wday != 0){
           result = 0;
         }else{
           if(hour < 3){
             result = 0;
           }else{
             result = 1;
           }
         }break;
       case 26: 
         if(wday != 0 && wday != 1){
           result = 0;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 0;
           }else{
             result = 1;
           }
         }else{
           result = 1;
         }break;
       case 27: 
         if(wday != 0 && wday != 1 && wday != 2){
           result = 0;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 0;
           }else{
             result = 1;
           }
         }else{
           result = 1;
         }break;
       case 28:
         if(wday != 0 && wday != 1 && wday != 2 && wday != 3){
           result = 0;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 0;
           }else{
             result = 1;
           }
         }else{
           result = 1;
         }break; 
       case 29: 
         if(wday != 0 && wday != 1 && wday != 2 && wday != 3 && wday != 4){
           result = 0;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 0;
           }else{
             result = 1;
           }
         }else{
           result = 1;
         }break;
       case 30: 
         if(wday != 0 && wday != 1 && wday != 2 && wday != 3 && wday != 4 && wday != 5){
           result = 0;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 0;
           }else{
             result = 1;
           }
         }else{
           result = 1;
         }break;
       case 31: 
         if(wday != 0){
           result = 1;
         }else{
           if(hour < 3){
             result = 0;
           }else{
             result = 1;
           }
         }
         break;
       default: result = 0; break;
     }
   }
   else if((mont + 1) == 10){
     switch(day){
       case 25: 
         if(wday != 0){
           result = 1;
         }else{
           if(hour < 3){
             result = 1;
           }else{
             result = 0;
           }
         }break;
       case 26: 
         if(wday != 0 && wday != 1){
           result = 1;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 1;
           }else{
             result = 0;
           }
         }else{
           result = 0;
         }break;
       case 27: 
         if(wday != 0 && wday != 1 && wday != 2){
           result = 1;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 1;
           }else{
             result = 0;
           }
         }else{
            result = 0;
         }break;
       case 28:
         if(wday != 0 && wday != 1 && wday != 2 && wday != 3){
           result = 1;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 1;
           }else{
             result = 0;
           }
         }else{
           result = 0;
         }break; 
       case 29: 
         if(wday != 0 && wday != 1 && wday != 2 && wday != 3 && wday != 4){
           result = 1;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 1;
           }else{
             result = 0;
           }
         }else{
           result = 0;
         }break;
       case 30: 
         if(wday != 0 && wday != 1 && wday != 2 && wday != 3 && wday != 4 && wday != 5){
           result = 1;
         }
         else if(wday == 0){
           if(hour < 3){
             result = 1;
           }else{
             result = 0;
           }
         }else{
           result = 0;
         }break;
       case 31: 
         if(wday != 0){
           result = 0;
         }else{
           if(hour < 3){
             result = 1;
           }else{
             result = 0;
           }
         }
         break;
       default: result = 1; break;
     }
   }else{
    result = 0;
   }
   return result;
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

bool compareDates(int y1,int m1,int d1,int h1,int mm1,int y2,int m2,int d2,int h2,int mm2){
  DateTime legal = DateTime(y1, m1, d1, h1, mm1, 0);
  DateTime syncHour(legal - TimeSpan(0,0,15,0));
  y1 = (int)syncHour.year();
  m1 = (int)syncHour.month();
  d1 = (int)syncHour.day();
  h1 = (int)syncHour.hour();
  mm1 = (int)syncHour.minute();
  if(y1>y2){
//    Serial.println(y1);
//    Serial.println(y2);
//    Serial.println("y1>y2");
    return 0;
  }
  else if(y1<y2){
    return 1;
  }
  else{
    if(m1>m2){
      return 0;
    }
    else if(m1<m2){
      return 1;
    }
    else{
      if(d1>d2){
        return 0;
      }
      else if(d1<d2){
        return 1;
      }
      else{
        if(h1>h2){
          return 0;
        }
        else if(h1<h2){
          return 1;
        }
        else{
          if(mm1>mm2){
            return 0;
          }
          else{
            return 1;
          }
        }
      }
    }
  }
}

/*
bool compareAccess(int h1,int m1,int h2,int m2){
  if(h1>h2){
    return 0;
  }
  else if(h1<h2){
    return 1;
  }
  else{
    if(m1>m2){
      return 0;
    }
    else {
      return 1;
    }
  }
}
*/

bool compareAccess(int hs, int ms, int h, int m, int hf, int mf, int delta){
    if(ms >= delta){
        ms = ms - delta;
    }
    else{
        hs = hs - 1;
        ms = 60 - (delta - ms);
    }
    
    if(mf < (60 - delta)){
        mf = mf + delta;
    }
    else{
        hf = hf + 1;
        mf = mf - (60 - delta);
    }
    printf("START TIME: %i:%i\n",hs,ms);
    printf("FINISH TIME: %i:%i\n",hf,mf);
    bool accessGranted = true;
    if(hf < hs){
        if(h <= hf || h >= hs){
            if(h == hf){
                if(m > mf){
                    accessGranted = false;
                }
            }
            if(h == hs){
                if(m < ms){
                    accessGranted = false;
                }
            }
        }
        else{
            accessGranted = false;
        }
    }
    else{
        if(h >= hs && h <= hf){
            if(h == hf){
                if(m > mf){
                    accessGranted = false;
                }
            }
            if(h == hs){
                if(m < ms){
                    accessGranted = false;
                }
            }
        }  
        else{
            accessGranted = false;
        }
    }
    return accessGranted;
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

// HTML web page to handle 3 input fields (input1, input2, input3)
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>

input::-webkit-outer-spin-button,
input::-webkit-inner-spin-button {
  opacity: 1;
  margin: 0;
}

body {font-family: Arial, Helvetica, sans-serif;}
* {box-sizing: border-box;}

/* Firefox */
input[type=number] {
  -moz-appearance: textfield;
  width: 100%;
  padding: 12px;
  border: 1px solid #ccc;
  border-radius: 4px;
  box-sizing: border-box;
  margin-top: 6px;
  margin-bottom: 16px;
  resize: vertical;
}

input[type=text], select, textarea {
  width: 100%;
  padding: 12px;
  border: 1px solid #ccc;
  border-radius: 4px;
  box-sizing: border-box;
  margin-top: 6px;
  margin-bottom: 16px;
  resize: vertical;
}

input[type=datetime-local], select, textarea {
  width: 100%;
  padding: 12px;
  border: 1px solid #ccc;
  border-radius: 4px;
  box-sizing: border-box;
  margin-top: 6px;
  margin-bottom: 16px;
  resize: vertical;
}

input[type=submit] {
  background-color: #04AA6D;
  color: white;
  padding: 12px 20px;
  border: none;
  border-radius: 4px;
  cursor: pointer;
}

input[type=submit]:hover {
  background-color: #45a049;
}

.container {
  border-radius: 5px;
  background-color: #f2f2f2;
  padding: 20px;
}
</style>
<title>Configuration Form</title>
</head>
<body>
<h3>Configuration Form</h3>
<div class="container">
  <form action="/get">
    <label for="fname">SSID WiFi SLAVE:</label>
    <input type="text" name="input1">
    <label for="fname">PASSWORD WiFi SLAVE:</label>
    <input type="text" name="input2">
    <label for="fname">MQTT BROKER:</label>
    <input type="text" name="input3">
    <label for="fname">Data e Ora: </label>
    <input type="datetime-local" name="input4">
    <label for="fname">Porte gestite dal Master (1 - 50):</label>
    <input type="number" name="input5" value="0" min="0" max="50">
    <label for="fname">Password QR Code:</label>
    <input type="text" name="input6">
    <input type="submit" value="Submit">
  </form>
</div>
</body>
</html>)rawliteral";

void notFound(AsyncWebServerRequest *request) {
  request->send(404, "text/plain", "Not found");
}

void setup()
{
  Serial.begin(250000);
  EEPROM.begin(EEPROM_SIZE);
  
  WiFi.macAddress(macAddressStation);
  sprintf(macAddressStr, "%02X%02X%02X%02X%02X%02X",macAddressStation[0],macAddressStation[1],macAddressStation[2],macAddressStation[3],macAddressStation[4],macAddressStation[5]);
  Serial.println("MAC ADDRESS:  ");
  macAddressStr[12] = '\0';
  Serial.println(macAddressStr);
  //SPI.begin();
  boot_start = EEPROM.read(49);

  if(boot_start == 0){
    /*
    if(!SD_MMC.begin("/sdcard",true)){
      Serial.println("SD Card Mount Failed");
      return;
    }
    */
    //sqlite3_initialize();

    pinMode(BLPin,OUTPUT);
    digitalWrite(BLPin, HIGH);
    
    pinMode(I2C_SCL,OUTPUT);
    
    pinMode(rs485En,OUTPUT);
    digitalWrite(rs485En, RS485Receive);
    delay(10);
    gateId = EEPROM.read(0);
    Serial.println("Number of gates: ");
    Serial.println(gateId);
  
    if(checkPassword() == true){
      setPassword();
    }
  
    Serial.printf("Access PASSWORD: \n");
    for(int i = 0; i < 33; i++){
      Serial.printf("%c",(char)pass[i]);
    }
  
    Serial.println();
    reader.setup();
    Serial.println("Setup QRCode Reader");
    reader.beginOnCore(1);
    Serial.println("Begin on Core 1");
    
    delay(500);

    Wire.begin(I2C_SDA, I2C_SCL);

    if (!rtc.begin()) {
      Serial.println("Couldn't find RTC");
      while (1);
    }else{
      Serial.println("RTC FOUND!");
    }  
      
    if (rtc.lostPower()) {
     Serial.println("RTC lost power, lets set the time!");
     rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    rtc.disable32K();
    rtc.writeSqwPinMode(DS3231_OFF);
    rtc.clearAlarm(1);
    rtc.clearAlarm(2);
    rtc.disableAlarm(1);
    rtc.disableAlarm(2);
    
    DateTime now = rtc.now();
    Serial.println("Current Date & Time: ");
    int year = (int)now.year();
    int month = (int)now.month();
    int day = (int)now.day();
    int wday = (int)now.dayOfTheWeek();
    int hour = (int)now.hour();
    int minute = (int)now.minute();
    int second = (int)now.second();
    int adj = detection_L_S_hour(month - 1,day,wday,hour);
    if(adj == 1){
      DateTime syncHour(now - TimeSpan(0,1,0,0));
      year = (int)syncHour.year();
      month = (int)syncHour.month();
      day = (int)syncHour.day();
      wday = (int)syncHour.dayOfTheWeek();
      hour = (int)syncHour.hour();
      minute = (int)syncHour.minute();
      second = (int)syncHour.second();
    }   
    Serial.print(year);
    Serial.print('/');
    Serial.print(month);
    Serial.print('/');
    Serial.print(day);
    Serial.print(" (");
    Serial.print(daysOfTheWeek[wday]);
    Serial.print(") ");
    Serial.print(hour);
    Serial.print(':');
    Serial.print(minute);
    Serial.print(':');
    Serial.print(second);
    Serial.println();


    xTaskCreate(
      Update_Date_Time,
      "Update_Date_Time",
      4096,
      NULL,
      1,
      NULL);

    delay(500);

    /*
    BLEDevice::init(macAddressStr);
    pAdvertising = BLEDevice::getAdvertising();
    BLEDevice::startAdvertising();
    setBeacon();
    // Start advertising
    pAdvertising->start();
    */
    
    //COMMENTARE BLE -- ALLEGERIMENTO
    //NimBLEDevice::init("Smart");
    //pAdvertising->setServiceData(dataUuid, std::string((char*)&count, sizeof(count))); 
    //pAdvertising->setAdvertisementType(BLE_GAP_CONN_MODE_NON);
    //pAdvertising->start();
    
  }
  
  else if(boot_start == 1){

    eg = xEventGroupCreate();
   
    xTaskCreate(
      update_slave_parameters,
      "update_slave_parameters",
      4096,
      NULL,
      1,
      NULL);
    
    pinMode(I2C_SCL,OUTPUT);
    pinMode(rs485En,OUTPUT);
    digitalWrite(rs485En, RS485Receive);

    delay(500);
    Wire.begin(I2C_SDA, I2C_SCL);
    if (! rtc.begin()) {
      Serial.println("Couldn't find RTC");
      while (1);
    }else{
      Serial.println("RTC FOUND!");
    }  
      
    //rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    if (rtc.lostPower()) {
     Serial.println("RTC lost power, lets set the time!");
     // Comment out below lines once you set the date & time.
     // Following line sets the RTC to the date & time this sketch was compiled
     rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
     // Following line sets the RTC with an explicit date & time
     // for example to set January 27 2017 at 12:56 you would call:
     // rtc.adjust(DateTime(2021, 1, 27, 12, 56, 0));
    }

    rtc.disable32K();
    rtc.writeSqwPinMode(DS3231_OFF);
    rtc.clearAlarm(1);
    rtc.clearAlarm(2);
    rtc.disableAlarm(1);
    rtc.disableAlarm(2);
    
    DateTime now = rtc.now();
    Serial.println("Current Date & Time: ");
    int year = (int)now.year();
    int month = (int)now.month();
    int day = (int)now.day();
    int wday = (int)now.dayOfTheWeek();
    int hour = (int)now.hour();
    int minute = (int)now.minute();
    int second = (int)now.second();
    int adj = detection_L_S_hour(month - 1,day,wday,hour);
    if(adj == 1){
      DateTime syncHour(now - TimeSpan(0,1,0,0));
      year = (int)syncHour.year();
      month = (int)syncHour.month();
      day = (int)syncHour.day();
      wday = (int)syncHour.dayOfTheWeek();
      hour = (int)syncHour.hour();
      minute = (int)syncHour.minute();
      second = (int)syncHour.second();
    }   
    Serial.print(year);
    Serial.print('/');
    Serial.print(month);
    Serial.print('/');
    Serial.print(day);
    Serial.print(" (");
    Serial.print(daysOfTheWeek[wday]);
    Serial.print(") ");
    Serial.print(hour);
    Serial.print(':');
    Serial.print(minute);
    Serial.print(':');
    Serial.print(second);
    Serial.println();
    
    char ssid_wifi[9];
    ssid_wifi[8] = '\0';
    char password_wifi[9];
    password_wifi[8] = '\0';
    for(int i = 0; i < 8; i++){
      ssid_wifi[i] = EEPROM.read(50 + i);
    }
    for(int j = 0; j < 8; j++){
      password_wifi[j] = EEPROM.read(58 + j);
    }
    
    WiFi.softAP(ssid_wifi, password_wifi);
    Serial.println();
    Serial.print("IP address: ");
    Serial.println(WiFi.softAPIP());
    
    // Send web page with input fields to client
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
      request->send_P(200, "text/html", index_html);
    });
  
    // Send a GET request to <ESP_IP>/get?input1=<inputMessage>
    server.on("/get", HTTP_GET, [] (AsyncWebServerRequest *request) {
     
    inputMessage1 = request->getParam(PARAM_INPUT_1)->value();
    inputMessage2 = request->getParam(PARAM_INPUT_2)->value();
    inputMessage3 = request->getParam(PARAM_INPUT_3)->value();
    inputMessage4 = request->getParam(PARAM_INPUT_4)->value();
    inputMessage5 = request->getParam(PARAM_INPUT_5)->value();
    inputMessage6 = request->getParam(PARAM_INPUT_6)->value();

    xEventGroupSetBitsFromISR(eg,TASK_1_BIT, &xHigherPriorityTaskWoken); 
    request->send(200, "text/html", "<br><a href=\"/\">Return to Home Page</a>");
    });
    
    server.onNotFound(notFound);
    server.begin();
    
  }
  
  else{
    EEPROM.write(49,0);
    EEPROM.commit();
    delay(1000);
    ESP.restart();
  }
}

void loop()
{ 
  if(boot_start == 0){
    //BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    struct QRCodeData qrCodeData;
    if (reader.receiveQrCode(&qrCodeData, 100))
      {
        if (qrCodeData.valid && alreadyOpened == false)
        {
          int payload_len = qrCodeData.payloadLen;
          //Serial.println(payload_len);
          total_len = decrypt_cbc(pass,iv_pass,( char *)qrCodeData.payload,decipheredTextOutput); 
          if(total_len > 0){
           char receivedPayload[total_len + 1];
           receivedPayload[total_len] = 0;   
           //Serial.println("\n\nDECIPHERED TEXT:");
           //Serial.println(total_len);
           for (int i = 0; i < total_len; i++) {
            //Serial.print((int)decipheredTextOutput[i]);
            receivedPayload[i] = (char)(decipheredTextOutput[i]);
           }     
           //NEW PART
           //Serial.println(receivedPayload);
           char * token = strtok(receivedPayload, " ");
           //Serial.printf("%s\n", token);   
           if(token == NULL || strlen(token) != 8){
            //Serial.println("BAD QR CODE");
           }
           else{
            //Serial.println(strlen(token));
            //Serial.print("\n");
            char idMessage[3];
            idMessage[2] = 0;
            for (int i = 0; i < 2; i++){
             idMessage[i] = (char)token[i]; 
             //Serial.println(idMessage[i]);
            }
            String idMessageString(idMessage);
            //Serial.println(idMessageString);
            if(idMessageString == "CO"){
             //configDone = true;
             //xEventGroupSetBitsFromISR(eg,TASK_1_BIT, &xHigherPriorityTaskWoken); 
             Serial.println("CONFIGURATION MODE");
             while(token != NULL){
               token = strtok(NULL, " ");
               if(token == NULL || strlen(token) != 16){ 
                //Serial.println("INVALID TOKEN");
                break;
               }
               else{
                 for(int i = 0; i < 16; i++){
                   EEPROM.write(50 + i, (char)token[i]);
                 }
                 EEPROM.write(49,1);
                 EEPROM.commit();
                 delay(1000);
                 for(int k = 0; k < 3; k++){
                   digitalWrite(rs485En, RS485Transmit);
                   delay(100); //50
                   digitalWrite(rs485En, RS485Receive);
                   delay(100); //50
                 }
                 ESP.restart();
               }  
              }
            }
            else if(idMessageString == "P1"){
             //Serial.printf("New QR Code Version\n");
              /*
             Serial.printf("\nHeap size: %d\n", ESP.getHeapSize());
             Serial.printf("Free Heap: %d\n", esp_get_free_heap_size());
             Serial.printf("Min Free Heap: %d\n", esp_get_minimum_free_heap_size());
             Serial.printf("Max Alloc Heap: %d\n", ESP.getMaxAllocHeap());
             */
             bool accessGranted = false;
             int idPerson[4];
             idPerson[3] = 0;
             int counter[4];
             counter[3]= 0;
             int z = 0;
              for(z=2;z<5;z++){
               //idPerson[z - 2] = (int)(decipheredTextOutput[z] - 33);
               idPerson[z - 2] = (int)(token[z] - 33);
               //Serial.println(idPerson[z-2]);
              }
              int identifier = (idPerson[0] << 12) | (idPerson[1] << 6) | (idPerson[2]);
              //Serial.println("IDENTIFIER");
              //Serial.println(identifier);
              for(z=5;z<8;z++){
               //counter[z - 5] = (int)(decipheredTextOutput[z] - 33);
               counter[z - 5] = (int)(token[z] - 33);
              }    
              int cnt = (counter[0] << 12) | (counter[1] << 6) | (counter[2]);
              //Serial.println("COUNTER");
              //Serial.println(cnt);
              int hour,minute,seconds,day,mont,year,wday,year_h,year_l,year_offset;
              int sizeMonth;
              DateTime now1 = rtc.now();
              hour=(int)now1.hour();
              minute=(int)now1.minute();
              seconds = (int) now1.second();
              day=(int)now1.day();
              wday=(int)now1.dayOfTheWeek();
              mont=((int)now1.month());
              year=((int)now1.year());    
                   
              int adj = detection_L_S_hour(mont - 1,day,wday,hour);
              if(adj == 1){
                DateTime syncHour(now1 - TimeSpan(0,1,0,0));
                year = (int)syncHour.year();
                mont = (int)syncHour.month();
                day = (int)syncHour.day();
                wday = (int)syncHour.dayOfTheWeek();
                hour = (int)syncHour.hour();
                minute = (int)syncHour.minute();
                seconds = (int)syncHour.second();
              }
              year = year - 1900;
              mont = mont - 1;
              year_h= (year + 1900) / 100;
              year_l = (year + 1900) - (year_h * 100);
              if ( year_l > 93){
                year_offset = 100 - year_l;
                year_l = 93;
              } else{
                year_offset = 0;
              }
              sizeMonth = monthArray[mont];
              int weekNum;
              bool lastWeek = false;
              if((year%400 == 0) || (year%4 == 0 && year%100 != 0)){
               sizeMonth = 29;
              }      
              //Serial.printf("TODAY DATE: %i-%i-%iT%i:%i\n",year + 1900,mont + 1,day,hour,minute);
              if(day>=1 && day<=7){
               //Serial.println("FIRST WEEK");
               weekNum = 1;
              }
              else if(day>=8 && day<=14){
               //Serial.println("SECOND WEEK");
               weekNum = 2;
              }
              else if(day>=15 && day <=21){
               //Serial.println("THIRD WEEK");
               weekNum = 3;
              }
              else if(day >= 22 && day <= 28){
               //Serial.println("FOURTH WEEK");
               weekNum = 4;
              }
              else{
               //Serial.println("FIFTH WEEK");
               weekNum = 5;
              }
              if((sizeMonth == 31) && (day >= 25 && day <= 31)){
               //Serial.print("LAST ");
               lastWeek = true;
              }
              else if((sizeMonth == 30) && (day >= 24 && day <= 30)){
               //Serial.print("LAST ");
               lastWeek = true;
              }
              else if((sizeMonth == 29) && (day >= 23 && day <= 29)){
               //Serial.print("LAST ");
               lastWeek = true;
              }
              else if((sizeMonth == 28) && (day >= 22 && day <= 28)){
               //Serial.print("LAST ");
               lastWeek = true;
              }
              else{
               //Serial.print("NOT LAST ");
               lastWeek = false;
              }
              while(token != NULL && accessGranted == false){
               bool fastAccessToken = true;
               token = strtok(NULL, " ");
               if(token == NULL || strlen(token) != 21){ 
                //Serial.println("INVALID TOKEN");
                fastAccessToken = false;
                break;
               }
               else{
                int flags = (int)(token[11] - 33);
                //Serial.printf("FLAG: %i\n",flags);
                D = (flags & (1 << 4)) >> 4;
                T = (flags & (1 << 3)) >> 3;
                W = (flags & (1 << 2)) >> 2;
                H = (flags & (1 << 1)) >> 1;
                M = flags & 1;  
                //Serial.printf("FLAGS: D = %d,T = %d,W = %d,H = %d,M = %d\n",D,T,W,H,M); 
                if(D == 1 && fastAccessToken == true){
                 //Serial.println("D==1 && fastAccessToken == true");
                 //Serial.println("CHECK DATE AND TIME\n");          
                 int startDate[4];
                 int finishDate[4];         
                 startDate[3] = 0;
                 finishDate[3] = 0;
                 int j = 0;
                 for(j=0;j<3;j++){
                  startDate[j] = (int)token[j];
                 }
                 MinuteS = 0;
                 HourS = 0;
                 DayS = startDate[2] - 33;
                 MonthS = startDate[1] - 33;
                 YearS = (startDate[0] - 33) + 2000;           
                 for(j = 3; j < 6; j++){
                  finishDate[j - 3] = (int)token[j];
                 }
                 MinuteF = 23;
                 HourF = 59;
                 DayF = finishDate[2] - 33;
                 MonthF = finishDate[1] - 33;
                 YearF = (finishDate[0] - 33) + 2000;
                 //Serial.println("START VALIDITY DATE");
                 //Serial.printf("%d-%d-%dT%d:%d\n",YearS,MonthS,DayS,HourS,MinuteS);
                 //Serial.println("FINSH VALIDITY DATE");
                 //Serial.printf("%d-%d-%dT%d:%d\n",YearF,MonthF,DayF,HourF,MinuteF);    
                 bool result;
                 //Serial.println("COMPARE 1");
                 result = compareDates(YearS,MonthS,DayS,HourS,MinuteS,year + 1900,mont + 1,day,hour,minute);
                 if(result == 1){
                  //Serial.println("COMPARE 2");
                  result = compareDates(year + 1900,mont + 1,day,hour,minute,YearF,MonthF,DayF,HourF,MinuteF);
                  if (result == 1){
                   //Serial.println("DATE OK");
                  }
                  else{
                   //Serial.println("ERROR FINISH VALIDITY DATE");
                   fastAccessToken = false;
                  }
                 }
                 else{
                  //Serial.println("ERROR START VALIDITY DATE");
                  fastAccessToken = false;
                 }  
                }
                if(T == 1 && fastAccessToken == true){
                 //Serial.println("T==1 && fastAccessToken == true");
                 //Serial.println("CHECK ACCESS");
                 bool result1;
                 int startHour = (int)token[6] - 33;
                 int finishHour = (int)token[7] - 33;
                 
                 accessHourS = startHour / 2;
                 if(startHour%2 == 0){
                  accessMinuteS = 0;
                 }else{
                  accessMinuteS = 30;
                 }
                 accessHourF = finishHour / 2;
                 if(accessHourF%2 == 0){
                  accessMinuteF = 0;
                 }else{
                  accessMinuteF = 30;
                 }
       
                 //Serial.printf("ACCESS TIME FROM %d:%d TO %d:%d",accessHourS,accessMinuteS,accessHourF,accessMinuteF);
                 result1 = compareAccess(accessHourS,accessMinuteS,hour,minute,accessHourF,accessMinuteF,15);
                 if(result1 == false){
                  fastAccessToken = false;
                 }
                 /*
                 result1 = compareAccess(accessHourS,accessMinuteS,hour,minute);
                 if(result1 == 1){
                  result1 = compareAccess(hour,minute,accessHourF,accessMinuteF);
                  if(result1 == 1){
                   //Serial.println("ACCESS DATE OK");
                  }
                  else{
                   //Serial.println("ERROR FINISH ACCESS DATE");
                   fastAccessToken = false;
                  }
                 }
                 else{
                  //Serial.println("ERROR START ACCESS DATE");
                  fastAccessToken = false;
                 }
                 */
                }
                if(W==1 && fastAccessToken == true){
                 //Serial.println("W==1 && fastAccessToken == true");
                 int feriali = (int)token[8] - 33; //da lunedi a sabato
                 int festivi = (int)token[9] - 33; //domenica
                 int result = 0;
                 //Serial.println(feriali);
                 //Serial.println(wday);
                 switch(wday){
                  case 0: if (festivi == 1){result = 1;} break;
                  case 1: result = feriali & 1; break;
                  case 2: result = (feriali >> 1) & 1;break;
                  case 3: result = (feriali >> 2) & 1;break;
                  case 4: result = (feriali >> 3) & 1;break;
                  case 5: result = (feriali >> 4) & 1;break;
                  case 6: result = (feriali >> 5) & 1;break;
                  default: break;
                 }
                 
                 if(feriali != 64){
                  if(result != 1){
                    fastAccessToken = false; 
                  }
                 }
                }
                
                if(M==1 && fastAccessToken == true){
                 //Serial.println("M==1 && fastAccessToken == true");
                 DayMessage = (int)(token[10] - 33);
                 //Serial.println(DayMessage);
                 if(DayMessage != day){
                  //Serial.println("NOT VALID DAY NUMBER");
                  fastAccessToken = false;
                 }
                }      
                
                if(H==0 && fastAccessToken == true){ //H = 1
                 //Serial.println("H==0 && fastAccessToken == true");
                 //calcolo Pasqua
                 int monthEaster;
                 int dayEaster;
                 int a = (int)((year + 1900)%19);
                 int b = (int)((year + 1900)%4);
                 int c = (int)((year + 1900)%7);
                 int d = (int)((19*a + 24)%30);
                 int e = (int)((2*b + 4*c + 6*d + 5)%7);
                 if(d+e<10){
                  monthEaster = 2;
                  dayEaster = d + e + 22;
                 } else{
                    monthEaster = 3;
                    dayEaster = d + e - 9;
                 }
                 if(day == dayEaster && mont == monthEaster){
                  fastAccessToken = false;
                  //Serial.println("HOLIDAY EASTER");
                 } else if(day == dayEaster + 1 && mont == monthEaster){
                    fastAccessToken = false;
                    //Serial.println("HOLIDAY DAY AFTER EASTER");
                 } else if(dayEaster == 31 && day == 1 && mont == monthEaster + 1){
                    fastAccessToken = false;
                    //Serial.println("HOLIDAY DAY AFTER EASTER");
                 }   
                 switch(mont){
                  case 0: if(day == 1 || day == 6){fastAccessToken=false; }break;
                  case 3: if(day == 25){fastAccessToken=false; }break;
                  case 4: if(day == 1){fastAccessToken=false; }break;
                  case 5: if(day == 2){fastAccessToken=false; }break;
                  case 7: if(day == 15){fastAccessToken=false; }break;
                  case 10: if(day == 1){fastAccessToken=false; }break;
                  case 11: if(day == 8 || day == 25){fastAccessToken=false; }break;
                 }
                }
               }
               if(fastAccessToken == true){
                //Serial.println("fastAccessToken == true");
                accessGranted = true;
               }                      
              }      
             //executeDBQuery_2(String(identifier));
             if((accessGranted == true && cnt >= dbAccessCnt) || (accessGranted == true && cnt == 0)){
              //Serial.println("ACCESS GRANTED"); 
              resourceBusy = true;   
              char openingDoor[25];//21
              openingDoor[0] = (char) (year_h + 33);
              openingDoor[1] = (char) (year_l + 33);
              openingDoor[2] = (char) (year_offset + 33);
              openingDoor[3] = (char) (mont + 1 + 33);
              openingDoor[4] = (char) (day + 33);
              openingDoor[5] = (char) (hour + 33);
              openingDoor[6] = (char) (minute + 33);
              openingDoor[7] = (char) (seconds + 33);
              openingDoor[8] = token[12];
              openingDoor[9] = token[13];
              openingDoor[10] = token[14];
              openingDoor[11] = token[15];
              openingDoor[12] = token[16];
              openingDoor[13] = token[17];
              openingDoor[14] = token[18];
              openingDoor[15] = token[19];
              openingDoor[16] = token[20];
              openingDoor[17] = (char) (idPerson[0] + 33); //no
              openingDoor[18] = (char) (idPerson[1] + 33); //no
              openingDoor[19] = (char) (idPerson[2] + 33); //no
              openingDoor[20] = 'O';
              openingDoor[21] = 'P';
              openingDoor[22] = 'E';
              openingDoor[23] = 'N';  
              openingDoor[24] = '\0'; //21
              String date = String(year + 1900) + String("-") + String(mont + 1) + String("-") + String(day); 
              String logFile = String ("/") + date + String(".txt");     
              String accessDate = String(identifier) + String("|") + date + String("T") + String(hour) + String("-") + String(minute) + String("\n");
              
              //SERIAL COMMUNICATION RS485 TO THE SELECTED GATE WITH ACK 
              int len_cipher = encrypt_cbc(pass,iv_pass,openingDoor,cipheredTextOutput);
              //Serial.println(len_cipher); 
              //char message[(len_cipher *2) + 1] = {00}; //verificare
              char message[65] = {00}; //verificare
              for(int j = 0; j < len_cipher; j++){
               sprintf(message+(j*2),"%02X",cipheredTextOutput[j]);
              }
              message[64]='\0';
              delay(100);
              bool ack = false;
              int n = 0;
              String message_str = String(message);
              String dataReceived;  
              //trasmetto il comando di apertura con timestamp.
              //lo ritrasmetto se non ricevo ack o dopo un timeout di 6 secondi

              //SENZA ACK START
              digitalWrite(rs485En, RS485Transmit);
              delay(50); 
              Serial.print(message_str); 
              Serial.print('\0');
              delay(50);
              digitalWrite(rs485En, RS485Receive);
              delay(100);
              //Serial.flush();
              alreadyOpened = true;
              /*
              for (int k = 0; k < 2; k++){
                  digitalWrite(rs485En, RS485Transmit);
                  delay(100);
                  digitalWrite(rs485En, RS485Receive); 
                  delay(100);
              }
              */
              //executeDBQuery_1(String(identifier),accessDate); 
              /*
              File file = SD_MMC.open(logFile, FILE_APPEND);
              if(!file){
               Serial.println("Failed to open file for appending");
               return;
              }
              file.print(accessDate);
              file.close();
              */
              //SENZA ACK END
              
              //CON ACK
              /*
              while(ack == false && n < 2){  
               ack = false;
               digitalWrite(rs485En, RS485Transmit);
               delay(50); 
               Serial.print(message_str); 
               delay(50);
               digitalWrite(rs485En, RS485Receive);
               unsigned long previousMillis = 0;
               unsigned long myTime = millis();  
               
               //String dataReceived;
               while(millis() - myTime  < 6000 && ack == false){
               if (Serial.available()){
                dataReceived = Serial.readStringUntil('\0');
                Serial.println(dataReceived);
                if(dataReceived.length() == 3){
                 char incomingReply [dataReceived.length() + 1];
                 dataReceived.toCharArray(incomingReply,dataReceived.length() + 1); 
                 char incomingReply_3[4] = {incomingReply[0],incomingReply[1],incomingReply[2],'\0'};
                 if(String(incomingReply_3) == "ACK"){
                  //Serial.println("ACK RECEIVED");
                   ack = true;
                   alreadyOpened = true;
                   for (int k = 0; k < 2; k++){
                    digitalWrite(rs485En, RS485Transmit);
                    delay(100);
                    digitalWrite(rs485En, RS485Receive); 
                    delay(100);
                   }
                   //executeDBQuery_1(String(identifier),accessDate); 
                   File file = SD_MMC.open(logFile, FILE_APPEND);
                   if(!file){
                     Serial.println("Failed to open file for appending");
                     return;
                   }
                   file.print(accessDate);
                   file.close();
                 }
                }
               } 
               delay(50); //100           
              }
              n += 1;
             }
             */
             //CON ACK
             /*
             Serial.printf("\nHeap size: %d\n", ESP.getHeapSize());
             Serial.printf("Free Heap: %d\n", esp_get_free_heap_size());
             Serial.printf("Min Free Heap: %d\n", esp_get_minimum_free_heap_size());
             Serial.printf("Max Alloc Heap: %d\n", ESP.getMaxAllocHeap());
             */
             //Serial.println("EXIT");
            }
            resourceBusy = false;
           }
           else{
            Serial.println("INVALID CODE");
           }
          }
         }  
       }
     }
    if(alreadyOpened == true && timesTrick < 3){
      timesTrick++;
    }
    else if(alreadyOpened == true && timesTrick >= 3){
      timesTrick = 0;
      alreadyOpened = false;
    }
    delay(50);//50
  }
  //delay(100);
}

void Update_Date_Time(void * parameter){
  Serial.println("Update Date Time TASK IS STARTING");
  int hour,minute,seconds,day,mont,year,year_h,year_l,year_offset,wday;
  DateTime date_time;
  delay(10000);
  while(true){
    if(resourceBusy == false){
      hour = 0;
      minute = 0;
      seconds = 0;
      day = 0;
      wday = 0;
      mont = 0;
      year = 0;
      year_h = 0;
      year_l = 0;
      year_offset = 0;
      date_time = rtc.now();
      Serial.println();
      
      wday = (int) date_time.dayOfTheWeek();
      hour=(int)date_time.hour();
      minute=(int)date_time.minute();
      seconds = (int)date_time.second();
      day=(int)date_time.day();
      mont=((int)date_time.month());
      year = ((int)date_time.year());
      //check if is the last sunday of October or the last Sunday of March
      int adj = detection_L_S_hour(mont - 1,day,wday,hour);
      if(adj == 1){
        DateTime syncHour(date_time - TimeSpan(0,1,0,0));
        year = (int)syncHour.year();
        mont = (int)syncHour.month();
        day = (int)syncHour.day();
        wday = (int)syncHour.dayOfTheWeek();
        hour = (int)syncHour.hour();
        minute = (int)syncHour.minute();
        seconds = (int)syncHour.second();
      }
      year_h= year / 100;
      year_l = year - (year_h * 100);
      if ( year_l > 93){
        year_offset = 100 - year_l;
        year_l = 93;
      } else{
        year_offset = 0;
      }
      
      Serial.println("UPDATE DATE AND TIME");
      Serial.print(year);
      Serial.print('-');
      Serial.print(mont);
      Serial.print('-');
      Serial.print(day);
      Serial.print('T');
      Serial.print(hour);
      Serial.print(':');
      Serial.print(minute);
      Serial.print(':');
      Serial.print(seconds);
      Serial.println();
      //Serial.println(year_h);
      //Serial.println(year_l);
      //Serial.println(year_offset);
      
      char incomingNumber[15]; //15
      incomingNumber[0] = 'U';
      incomingNumber[1] = 'P';
      incomingNumber[2] = (char) (year_h + 33);
      incomingNumber[3] = (char) (year_l + 33);
      incomingNumber[4] = (char) (year_offset + 33);
      incomingNumber[5] = '-';
      incomingNumber[6] = (char) (mont + 33);
      incomingNumber[7] = '-';
      incomingNumber[8] = (char) (day + 33);
      incomingNumber[9] = (char) (wday + 33);
      incomingNumber[10] = (char) (hour + 33);
      incomingNumber[11] = ':';
      incomingNumber[12] = (char) (minute + 33);
      incomingNumber[13] = (char) (seconds + 33);
      incomingNumber[14] = '\0'; 
      /*
      for(int i = 0; i < 12; i++){
        incomingNumber[14 + i] = macAddressStr[i];
      }
      incomingNumber[26] = '\0';
      */
      unsigned char cipheredPassOutput[1024];
      int len_cipher = encrypt_cbc(pass,iv_pass,incomingNumber,cipheredPassOutput);
      char message[(len_cipher *2) + 1] = {00};
      for(int j = 0; j < len_cipher; j++){
        sprintf(message+(j*2),"%02X",cipheredPassOutput[j]);
      }
      String replyStr = String(message);
      delay(50); 
      digitalWrite(rs485En, RS485Transmit);
      delay(10); //50
      Serial.print(replyStr); 
      delay(10); //50
      digitalWrite(rs485En, RS485Receive); 
      unsigned long myTime = millis();
      while(millis() - myTime < 900000){
        //15 minute
        delay(50); 
      }
    }else{
      unsigned long myTime = millis();
      while(millis() - myTime < 60000){
        //1 minute
        delay(50); 
      }
    }
  }
  vTaskDelete(NULL);
}

void update_slave_parameters(void * parameter){
  Serial.println("UPDATE SLAVE PARAMETERS TASK IS STARTING");
  while(true){
    EventBits_t xbit = xEventGroupWaitBits(eg, TASK_1_BIT, pdTRUE, pdTRUE, portMAX_DELAY);
    Serial.println(inputMessage1); //SSID SLAVE
    int len_input_1 = inputMessage1.length();
    int len_input_2 = inputMessage2.length();
    int len_input_3 = inputMessage3.length();
    int len_input_4 = inputMessage4.length();
    int len_input_5 = inputMessage5.length();
    int len_input_6 = inputMessage6.length();
    if(len_input_1 != 0){
      Serial.println("INVIO SSID AGLI SLAVE");
      char incomingMessage1 [len_input_1 + 1];
      inputMessage1.toCharArray(incomingMessage1,len_input_1 + 1);
      char incomingNumber[len_input_1 + 4]; // da 0 a 25, 26 = '\0'
      incomingNumber[0] = 'S';
      incomingNumber[1] = 'S';
      incomingNumber[2] = (char)(len_input_1 + 33);
      incomingNumber[len_input_1 + 3] = '\0';
      for(int i = 0; i < len_input_1;i++){
        incomingNumber[i + 3] = incomingMessage1[i];
      }
      unsigned char cipheredPassOutput[1024];
      int len_cipher = encrypt_cbc(pass,iv_pass,incomingNumber,cipheredPassOutput);
      char message[(len_cipher *2) + 1] = {00};
      for(int j = 0; j < len_cipher; j++){
        sprintf(message+(j*2),"%02X",cipheredPassOutput[j]);
      }
      String replyStr = String(message);
      delay(50); 
      digitalWrite(rs485En, RS485Transmit);
      delay(10); //50
      Serial.print(replyStr); 
      delay(10); //50
      digitalWrite(rs485En, RS485Receive); 
      unsigned long myTime = millis();
      while(millis() - myTime < 3000){
        //wait approx. 3 seconds
      }
    }
    Serial.println(inputMessage2); //PASSWORD WIFI SLAVE
    if(len_input_2 != 0){
      Serial.println("INVIO WIFI PASSWORD AGLI SLAVE");
      char incomingMessage2 [len_input_2 + 1];
      inputMessage2.toCharArray(incomingMessage2,len_input_2 + 1);
      char incomingNumber2[len_input_2 + 4]; // da 0 a 25, 26 = '\0'
      incomingNumber2[0] = 'P';
      incomingNumber2[1] = 'A';
      incomingNumber2[2] = (char)(len_input_2 + 33);
      incomingNumber2[len_input_2 + 3] = '\0';
      for(int i = 0; i < len_input_2;i++){
        incomingNumber2[i + 3] = incomingMessage2[i];
      }
      unsigned char cipheredPassOutput[1024];
      int len_cipher = encrypt_cbc(pass,iv_pass,incomingNumber2,cipheredPassOutput);
      char message[(len_cipher *2) + 1] = {00};
      for(int j = 0; j < len_cipher; j++){
        sprintf(message+(j*2),"%02X",cipheredPassOutput[j]);
      }
      String replyStr = String(message);
      delay(50); 
      digitalWrite(rs485En, RS485Transmit);
      delay(10); //50
      Serial.print(replyStr); 
      delay(10); //50
      digitalWrite(rs485En, RS485Receive); 
      unsigned long myTime = millis();
      while(millis() - myTime < 3000){
        //wait approx. 3 seconds
      }
    }
    Serial.println(inputMessage3); //MQTT BROKER
    if(len_input_3 != 0){
      Serial.println("INVIO MQTT BROKER AGLI SLAVE");
      char incomingMessage3 [len_input_3 + 1];
      inputMessage3.toCharArray(incomingMessage3,len_input_3 + 1);
      char incomingNumber3[len_input_3 + 4]; // da 0 a 25, 26 = '\0'; + 3
      incomingNumber3[0] = 'B';
      incomingNumber3[1] = 'R';
      incomingNumber3[2] = (char)(len_input_3 + 33);
      incomingNumber3[len_input_3 + 3] = '\0';
      for(int i = 0; i < len_input_3;i++){
        incomingNumber3[i + 3] = incomingMessage3[i];
      }
      unsigned char cipheredPassOutput[1024];
      int len_cipher = encrypt_cbc(pass,iv_pass,incomingNumber3,cipheredPassOutput);
      char message[(len_cipher *2) + 1] = {00};
      for(int j = 0; j < len_cipher; j++){
        sprintf(message+(j*2),"%02X",cipheredPassOutput[j]);
      }
      String replyStr = String(message);
      delay(50); 
      digitalWrite(rs485En, RS485Transmit);
      delay(10); //50
      Serial.print(replyStr); 
      delay(10); //50
      digitalWrite(rs485En, RS485Receive);
      unsigned long myTime = millis();
      while(millis() - myTime < 3000){
        //wait approx. 3 seconds
      }
    }
    Serial.println(inputMessage4); //Data e ora --> Salvo in locale
    if(len_input_4 != 0){
      Serial.println("AGGIORNO RTC");
      char incomingMessage4 [len_input_4 + 1];
      inputMessage4.toCharArray(incomingMessage4,len_input_4 + 1);
      int yearInt;
      int monthInt;
      int dayInt;
      int wday;
      int hourInt;
      int minuteInt;
      sscanf(incomingMessage4,"%4d-%2d-%2dT%2d:%2d",&yearInt,&monthInt,&dayInt,&hourInt,&minuteInt);
      Serial.println(yearInt);
      Serial.println(monthInt);
      Serial.println(dayInt);
      Serial.println(hourInt);
      Serial.println(minuteInt);
      wday = dayofweek(dayInt,monthInt,yearInt);
      Serial.println(wday);
      
      int adj = detection_L_S_hour(monthInt - 1,dayInt,wday,hourInt);
      if(adj == 1){
       DateTime legal = DateTime(yearInt, monthInt, dayInt, hourInt, minuteInt, 0);
       DateTime syncHour(legal + TimeSpan(0,1,0,0));
       yearInt = (int)syncHour.year();
       monthInt = (int)syncHour.month();
       dayInt = (int)syncHour.day();
       wday = (int)syncHour.dayOfTheWeek();
       hourInt = (int)syncHour.hour();
       minuteInt = (int)syncHour.minute();
      }
      Serial.println("UPDATE RTC INTERNAL");
      Serial.print(yearInt);
      Serial.print('-');
      Serial.print(monthInt);
      Serial.print('-');
      Serial.print(dayInt);
      Serial.print('T');
      Serial.print(hourInt);
      Serial.print(':');
      Serial.print(minuteInt);
      Serial.println();
      rtc.adjust(DateTime(yearInt, monthInt, dayInt, hourInt, minuteInt, 0));
      unsigned long myTime = millis();
      while(millis() - myTime < 1000){
        //wait approx. 3 seconds
      }
    }
    Serial.println(inputMessage5); //Numero Porte --> Salvo in locale
    if(inputMessage5.toInt() != 0){
      Serial.println("SALVO NUMERO PORTE IN FLASH");
      int idInt = inputMessage5.toInt();
      gateId = idInt;
      EEPROM.write(0,idInt);
      unsigned long myTime = millis();
      while(millis() - myTime < 1000){
        //wait approx. 3 seconds
      }
    }
    Serial.println(inputMessage6); //PASSWORD QR COde
    if(len_input_6 != 0){
      Serial.println("SALVO QR PASSWORD IN FLASH");
      
      char incomingMessage6 [len_input_6 + 1];
      unsigned char encrypt[len_input_6 + 1];
      inputMessage6.toCharArray(incomingMessage6,len_input_6 + 1);
      incomingMessage6[len_input_6] = '\0';
      encrypt[len_input_6] = '\0';
      //Serial.println("FIRST");
      Serial.println(incomingMessage6);
      for (int i = 0;i < len_input_6;i++){
        encrypt[i] = (unsigned char)incomingMessage6[i];
      }
      Serial.println("INVIO QR PASSWORD AGLI SLAVE");
      char incomingNumber6[len_input_6 + 3]; // da 0 a 25, 26 = '\0'
      incomingNumber6[0] = 'Q';
      incomingNumber6[1] = 'R';
      incomingNumber6[len_input_6 + 2] = '\0';
      for(int i = 0; i < len_input_6;i++){
        incomingNumber6[i + 2] = incomingMessage6[i]; 
      }
      unsigned char cipheredPassOutput[1024];
      int len_cipher = encrypt_cbc(pass,iv_pass,incomingNumber6,cipheredPassOutput);
      char message[(len_cipher *2) + 1] = {00};
      for(int j = 0; j < len_cipher; j++){
        sprintf(message+(j*2),"%02X",cipheredPassOutput[j]);
      }
      String replyStr = String(message);
      delay(50); 
      digitalWrite(rs485En, RS485Transmit);
      delay(10); //50
      Serial.print(replyStr); 
      delay(10); //50
      digitalWrite(rs485En, RS485Receive);
      unsigned long myTime = millis();
      while(millis() - myTime < 10000){
        //wait approx. 3 seconds
      }
      
      //Serial.println("MD5  encryption");
      mbedtls_md5_context md5_ctx;
      unsigned char decrypt[16];
      mbedtls_md5_init(&md5_ctx);
      mbedtls_md5_starts(&md5_ctx);
      mbedtls_md5_update(&md5_ctx, encrypt, strlen((char *)encrypt));
      mbedtls_md5_finish(&md5_ctx, decrypt);
      //printf("MD5 Before encryption : %s\n", incomingMessage6);
      char qr_password[33];
      qr_password[32] = '\0';
      for(int i = 0; i < 16; i++)
      {
        sprintf(qr_password + (i*2),"%02X",decrypt[i]);
      }
      //Serial.println(qr_password);
      mbedtls_md5_free(&md5_ctx);
      int addr = 1;
      for(int j = 0; j < 32; j++){
        EEPROM.write(addr,qr_password[j]);
        addr = addr + 1;
      }
      EEPROM.commit();
      myTime = millis();
      while(millis() - myTime < 1000){
        //wait approx. 3 seconds
      }
    }
    
    char incomingNumberFinal[17]; // da 0 a 25, 26 = '\0'
    incomingNumberFinal[0] = 'E';
    incomingNumberFinal[1] = 'N';
    incomingNumberFinal[2] = 'D';
    incomingNumberFinal[3] = 'C';
    incomingNumberFinal[16] = '\0';
    for(int i = 0; i < 12; i++){
        incomingNumberFinal[4 + i] = macAddressStr[i];
    }
    unsigned char cipheredPassOutput[1024];
    int len_cipher = encrypt_cbc(pass,iv_pass,incomingNumberFinal,cipheredPassOutput);
    char message[(len_cipher *2) + 1] = {00};
    for(int j = 0; j < len_cipher; j++){
     sprintf(message+(j*2),"%02X",cipheredPassOutput[j]);
    }
    String replyStr = String(message);
    delay(50); 
    digitalWrite(rs485En, RS485Transmit);
    delay(10); //50
    Serial.print(replyStr); 
    delay(10); //50
    digitalWrite(rs485En, RS485Receive);
    unsigned long myTime = millis();
    while(millis() - myTime < 3000){
      //wait approx. 3 seconds
    }
    EEPROM.write(49,0);
    EEPROM.commit();
    while(millis() - myTime < 3000){
      //wait approx. 3 seconds
    }
    ESP.restart(); 
  }
  vTaskDelete(NULL);
}
