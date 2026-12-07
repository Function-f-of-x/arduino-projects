#include <Arduino.h>
#include <RTCLib.h>
#include <ctime>

#define DEBUG_MODE
#define BUZZER_PIN PA0
#define ESP_FLASH_PIN PB12

void serialPOST(const String& msg);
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
  Serial1.begin(115200);
  ESPSerial.begin(115200);

  pinMode(ESP_FLASH_PIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  
  if (!rtc.begin()) {
    serialPOST("FAIL:RTC");
  }

  serialPOST("READY");

  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(__DATE__, __TIME__));
  }
}

void loop() {
  if (digitalRead(ESP_FLASH_PIN) == 0) {
    unsigned long txTimer = millis();
    const auto LED_BUILTIN_FAST = digitalPinToPinName(LED_BUILTIN);
    bool isLedOn = false;
    digitalWriteFast(LED_BUILTIN_FAST, LOW);
    while (true) {
      if (Serial1.available() && ESPSerial.availableForWrite()) {
        ESPSerial.write(Serial1.read());
      }
      if (ESPSerial.available() && Serial1.availableForWrite()) {
        Serial1.write(ESPSerial.read());
      }
    }
  }

  if (ESPSerial.available()) {
    String msg = serialGET();

    // if (needTime) {
    //   if (msg.startsWith("PROVIDE_TIME:")) {
    //     long timestamp = msg.substring(msg.indexOf(':') + 1).toInt();
    //     rtc.adjust(DateTime(timestamp));
    //     needTime = false;
    //     needUserAction = false;
    //   } else if (msg == "NTP_NOT_AVAILABLE") {
    //     beepTimer = millis();
    //     needUserAction = true;
    //   }
    // }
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

void serialPOST(const String& msg) {
  ESPSerial.println("POST:" + msg);
  Serial1.println("POST:" + msg);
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
  Serial1.println("GET:" + msg);
  return msg;
}

void serialDEBUG([[maybe_unused]] const String& msg) {
#ifndef DEBUG_MODE
  return;
#endif

  ESPSerial.println("DEBUG:" + msg);
  Serial1.println("DEBUG:" + msg);
}
