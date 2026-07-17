#include <Arduino.h>
#line 1 "C:\\Users\\Klim\\VS Coding\\GitHub\\arduino-projects\\!Sketches\\STM32\\stm_test\\stm_test.ino"
#line 1 "C:\\Users\\Klim\\VS Coding\\GitHub\\arduino-projects\\!Sketches\\STM32\\stm_test\\stm_test.ino"
void setup();
#line 6 "C:\\Users\\Klim\\VS Coding\\GitHub\\arduino-projects\\!Sketches\\STM32\\stm_test\\stm_test.ino"
void loop();
#line 1 "C:\\Users\\Klim\\VS Coding\\GitHub\\arduino-projects\\!Sketches\\STM32\\stm_test\\stm_test.ino"
void setup() {
  Serial.begin(115200);
  pinMode(PC13, OUTPUT);
}

void loop() {
  Serial.println("alive");
  digitalWrite(PC13, !digitalRead(PC13));
  delay(1000);
}
