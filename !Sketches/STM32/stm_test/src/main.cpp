#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  pinMode(PC13, OUTPUT);
}

void loop() {
  Serial.println("alive");
  digitalWrite(PC13, !digitalRead(PC13));
  delay(1000);
}

