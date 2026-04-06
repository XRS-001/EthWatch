#include <Adafruit_GFX.h>   
#include <Adafruit_ST7789.h> 
#include <SPI.h>
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <stdlib.h>
#include <FreeMono12pt7b.h>
WiFiMulti wifiMulti;

Adafruit_ST7789 tft = Adafruit_ST7789(12, 33, 27, 15);
long block_number = 0;
bool block_number_updated = false;

int charge = 0;
bool charge_updated = false;

int hours_through_day = 0;
int mins_through_hour = 0;
bool time_updated = false;

void setup() {
  Serial.begin(115200);
  tft.init(240, 320, SPI_MODE3);
  tft.fillScreen(ST77XX_BLACK);
  tft.setRotation(45);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setTextWrap(true);
  tft.setFont(&FreeMono12pt7b);

  tft.fillRect(164, 120, 4, 160, 0x7BEF);

  tft.fillRect(164, 0, 4, 60, 0x7BEF);
  tft.fillRect(0, 60, 320, 4, 0x7BEF);

  tft.fillRect(148, 118, 34, 34, 0x7BEF);
  tft.fillRect(150, 120, 30, 30, 0xF81F);

  tft.fillRect(148, 158, 34, 34, 0x7BEF);
  tft.fillRect(150, 160, 30, 30, 0xF81F);

  tft.fillRect(148, 198, 34, 34, 0x7BEF);
  tft.fillRect(150, 200, 30, 30, 0xF81F);

  Serial.println();
  Serial.println();
  Serial.println();

  for (uint8_t t = 4; t > 0; t--) {
    Serial.printf("[SETUP] WAIT %d...\n", t);
    Serial.flush();
    delay(1000);
  }

  wifiMulti.addAP("Vodafone-HG1", "Fionn1809");
}

void loop() {
  int rawLevel = analogRead(A13) * 2;
  int batteryLevel = map(rawLevel, 3200, 4200, 0, 100);
  if (batteryLevel != charge) {
    charge_updated = true;
    charge = batteryLevel;
  }
  else {
    charge_updated = false;
  }
  // wait for WiFi connection
  if ((wifiMulti.run() == WL_CONNECTED)) {

    HTTPClient http;

    Serial.print("[HTTP] begin...\n");
    // configure traged server and url
    http.begin("https://ethereum-rpc.publicnode.com");  //HTTP
    http.addHeader("Content-Type", "application/json");   
    
    Serial.print("[HTTP] POST...\n");

    StaticJsonDocument<200> doc;
    doc["method"] = "eth_blockNumber";
    JsonArray data = doc.createNestedArray("params");
    doc["id"] = 1;
    doc["jsonrpc"] = "2.0";
   
    String requestBody;
    serializeJson(doc, requestBody);
    Serial.print("Get block height.\n");
    int httpCode = http.POST(requestBody);

    // httpCode will be negative on error
    if (httpCode > 0) {
      // HTTP header has been send and Server response header has been handled
      Serial.printf("[HTTP] POST... code: %d\n", httpCode);

      // file found at server
      if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();

        JsonDocument deserializedDoc;
        deserializeJson(deserializedDoc, payload);
        long new_block = strtol(deserializedDoc["result"], NULL, 16);
        if (new_block != block_number) {
          block_number = new_block;
          block_number_updated = true;
          int seconds_through_day = div(int(block_number - 24787818) * 12, 86400).rem;
          auto calc = div(seconds_through_day, 3600);
          hours_through_day = calc.quot;
          int _mins_through_hour = div(calc.rem, 60).quot;
          if (_mins_through_hour != mins_through_hour) {
            time_updated = true;
            mins_through_hour = _mins_through_hour;
          }
          else {
            time_updated = false;
          }
        }
        else {
          block_number_updated = false;
        }
      }
    } else {
      Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
  }
  if (block_number_updated) {
    tft.setCursor(50, 100);
    tft.fillRect(50, 75, 230, 30, ST77XX_BLACK);
    char buffer[14];
    tft.print("Slot: ");
    tft.print(ultoa(block_number, buffer));
    if (time_updated) {
      tft.fillRect(210, 20, 100, 30, ST77XX_BLACK);
      tft.setCursor(210, 35);
      if (hours_through_day < 10) tft.print("0");
      tft.print(hours_through_day);
      tft.print(":");
      if (mins_through_hour < 10) tft.print("0");
      tft.print(mins_through_hour);
    }

  }
  if (charge_updated) {
    tft.fillRect(0, 20, 160, 25, ST77XX_BLACK);
    tft.setCursor(0, 35);
    tft.print("Charge: ");
    tft.print(batteryLevel);
    tft.print("%");
  }
  delay(4000);
}

char *ultoa(unsigned long val, char *s)
{
    char *p = s + 13;
    *p = '\0';
    do {
        if ((p - s) % 4 == 2)
            *--p = ',';
        *--p = '0' + val % 10;
        val /= 10;
    } while (val);
    return p;
}

