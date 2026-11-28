#include <Arduino.h>
#include <RTCLib.h>
#include <fmt.h>

#define DEBUG_MODE

void serialPOST(String msg);
String serialGET();
Uart ESPSerial(PA3, PA2);

unsigned long checkTimer;
unsigned long waitTimer;
unsigned long timestampTimer;

bool isWaiting = false;
bool espConnected = false;

void setup() {
  ESPSerial.begin(115200);
  serialPOST("READY");
}

void loop() {
  if (ESPSerial.available()) {
    String msg = serialGET();

  }

  if (!isWaiting && millis() - checkTimer >= 1000) {
    serialPOST("CHECK");
    isWaiting = true;
    waitTimer = millis();
  }
  if (isWaiting && millis() - waitTimer >= 200) {
    espConnected = false;
    isWaiting = false;
  }
}

void serialPOST(String msg) {
  ESPSerial.println("POST:" + msg);
}

String serialGET() {
  checkTimer = millis();
  isWaiting = false;
  espConnected = true;
  String msg = ESPSerial.readStringUntil('\n');
  if (msg.startsWith("GET:") || msg.startsWith("GET:")) {
    return "";
  }
  msg.replace("POST:", "");
  msg.trim();
  ESPSerial.println("GET:" + msg);
  return msg;
}

void serialDEBUG(String msg) {
#ifndef DEBUG_MODE
  return;
#endif

  ESPSerial.println("DEBUG:" + msg);
}
