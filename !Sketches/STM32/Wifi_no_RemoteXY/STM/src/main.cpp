#include <Arduino.h>

#define LED_LOW HIGH
#define LED_HIGH LOW

void serialPOST(String msg);
String serialGET();
HardwareSerial Serial2(PA3, PA2);

unsigned long checkTimer;
unsigned long waitTimer;

bool isWaiting = false;
bool ledState = false;
bool espConnected = false;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LED_LOW);

  Serial2.begin(115200);
  serialPOST("READY");
}

void loop() {
  if (Serial2.available()) {
    String msg = serialGET();

    if (msg == "ON") {
      ledState = true;
      digitalWrite(LED_BUILTIN, LED_HIGH);
      serialPOST("ON");
    } else if (msg == "OFF") {
      ledState = false;
      digitalWrite(LED_BUILTIN, LED_LOW);
      serialPOST("OFF");
    } else if (msg == "TOGGLE") {
      ledState = !ledState;
      digitalWrite(LED_BUILTIN, ledState ? LED_HIGH : LED_LOW);
      serialPOST(ledState ? "ON" : "OFF");
    }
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
  Serial2.println("POST:" + msg);
}

String serialGET() {
  checkTimer = millis();
  isWaiting = false;
  espConnected = true;
  String msg = Serial2.readStringUntil('\n');
  if (msg.startsWith("GET:")) {
    return "";
  }
  msg.replace("POST:", "");
  msg.trim();
  Serial2.println("GET:" + msg);
  return msg;
}
