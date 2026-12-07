#include <Arduino.h>
#include <RTClib.h>
#include <ctime>
#include <ArduinoJson.h>


RTC_DS1307 rtc;

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

  if (rtc.begin()) {
    Serial.println("rtc not found :(");
    while (true) {
      digitalWrite(LED_BUILTIN, HIGH);
      delay(500);
      digitalWrite(LED_BUILTIN, LOW);
      delay(500);
    }
  }

  if (rtc.isrunning() != 0) {
    rtc.adjust(DateTime(__DATE__, __TIME__));
    Serial.println("set clcok to compile time");
  }

  std::time_t epoch = rtc.now().unixtime();
  JsonDocument jsonion_riiiiiiiiiiiiiing;

  //deserializeJson(jsonion_riiiiiiiiiiiiiing)
}

void loop() {}