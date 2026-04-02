#include <Wire.h>
#include "fallDetection.h"
#include "configFirebsae.h"

// master device
const int mq135Pin = 32;
const int mq7Pin = 35;
const int SLAVE_ADDR = 0x08; // I2C address of Arduino Nano

float dustDensity = 0;
float temperature = 0;
float humidity = 0;

unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = 2000;

String rxBuffer = "";
FALLDETECTION gyro;
CONFIGFIREBASE conf;

void parseSlaveData(String data) {
  int dIdx = data.indexOf("D:");
  int tIdx = data.indexOf(",T:");
  int hIdx = data.indexOf(",H:");
  if (dIdx != -1 && tIdx != -1 && hIdx != -1) {
    dustDensity = data.substring(dIdx + 2, tIdx).toFloat();
    temperature = data.substring(tIdx + 3, hIdx).toFloat();
    humidity    = data.substring(hIdx + 3).toFloat();
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  gyro.initMPU();
  delay(1000);
  conf.initFirebase();
  delay(1500);
  Serial.println("Master ready");
}

void loop() {
  unsigned long now = millis();

  if (now - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = now;

    int mq135Val = analogRead(mq135Pin);
    int mq7Val   = analogRead(mq7Pin);

    String payload = "CO:" + String(mq135Val) + ",AQ:" + String(mq7Val);
    if (mq135Val > 2500 || mq7Val > 3000) {
      payload += ",ON";
    }

    Wire.beginTransmission(SLAVE_ADDR);
    Wire.write((const uint8_t*)payload.c_str(), payload.length());
    byte error = Wire.endTransmission();

    if (error == 0) {
      Serial.println("Sent to slave: " + payload);
    } else {
      Serial.print("I2C send error: ");
      Serial.println(error);
    }

    delay(50); 
    Wire.requestFrom(SLAVE_ADDR, 32); 

    String received = "";
    while (Wire.available()) {
      char c = Wire.read();
      if (c != '\0') received += c;
    }

    if (received.length() > 0) {
      Serial.println("From slave: " + received);
      parseSlaveData(received);
    }
    conf.sendFirebaseData(mq135Val, mq7Val, dustDensity, temperature, gyro.isPersonFainted());
    Serial.print("CO: ");   Serial.println(mq135Val);
    Serial.print("AQ: ");   Serial.println(mq7Val);
    Serial.print("Dust: "); Serial.println(dustDensity);
    Serial.print("Temp: "); Serial.println(temperature);
    Serial.print("Humd: "); Serial.println(humidity);
  }
}