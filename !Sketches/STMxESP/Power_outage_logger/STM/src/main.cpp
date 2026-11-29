#include <Arduino.h>
#include <RTCLib.h>
#include <fmt.h>

#define DEBUG_MODE
#define BUZZER_PIN PA0

void serialPOST(String msg);
String serialGET();
Uart ESPSerial(PA3, PA2);

RTC_DS1307 rtc;

unsigned long checkTimer;
unsigned long waitTimer;
unsigned long timestampTimer;
unsigned long beepTimer;

bool isWaiting = false;
bool needTime = false;
bool needUserAction = false;
bool espConnected = false;

void setup() {
  ESPSerial.begin(115200);
  if (!rtc.begin()) {
    serialPOST("RTC_FAIL");
  }

  serialPOST("READY");

  if (!rtc.isrunning()) {
    serialPOST("REQUEST_TIME");
    needTime = true;
  }
}

void loop() {
  if (ESPSerial.available()) {
    String msg = serialGET();
    if (needTime) {
      if (msg.startsWith("PROVIDE_TIME:")) {
        long timestamp = msg.substring(msg.indexOf(':') + 1).toInt();
        rtc.adjust(DateTime(timestamp));
        needTime = false;
        needUserAction = false;
      } else if (msg == "TIME_NOT_AVAILABLE") {
        beepTimer = millis();
        needUserAction = true;
      }
    }
  } 

  if (needUserAction && millis() - beepTimer >= 2000) {
    beepTimer = millis();
    tone(BUZZER_PIN, 1000, 1000);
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
