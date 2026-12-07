#include <Arduino.h>
#include <RTCLib.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <ctime>
#include <string_view>

#define DEBUG_MODE
#define BUZZER_PIN PA0
#define ESP_FLASH_PIN PB12

void parseValues(std::array<uint32_t, 512>& values, std::string_view values_str);
void serialPOST(const String& msg);
String serialGET();
void serialDEBUG(const String& msg);
void weAreFucked();

Uart ESPSerial(PA3, PA2);

RTC_DS1307 rtc;

unsigned long checkTimer;
unsigned long waitTimer;
unsigned long timestampTimer;
unsigned long beepTimer;
unsigned long timeRequestTimer;

bool isWaiting = false;
bool needTime = false;
bool needUserAction = false;
bool espConnected = false;
bool isBootLogDone = false;

void setup() {
  pinMode(ESP_FLASH_PIN, INPUT_PULLUP);

  Serial1.begin(115200);
  ESPSerial.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  if (digitalRead(ESP_FLASH_PIN) == 0) {
    digitalWriteFast(digitalPinToPinName(LED_BUILTIN), LOW);
    while (true) {
      if (Serial1.available() > 0 && ESPSerial.availableForWrite() > 0) {
        ESPSerial.write(Serial1.read());
      }
      if (ESPSerial.available() > 0 && Serial1.availableForWrite() > 0) {
        Serial1.write(ESPSerial.read());
      }
    }
  }

  if (!rtc.begin()) {
    serialPOST("FAIL:RTC");
    weAreFucked();
  }

  serialPOST("READY");

  serialDEBUG(String("WRITE_VALUE:") + rtc.now().unixtime());
  
  char time_format[] = "DDD, DD MMM YYYY hh:mm:ss";
  if (rtc.isrunning() == 0) {
    rtc.adjust(DateTime(__DATE__, __TIME__));
    serialDEBUG(String("TIME_HAS_BEEN_SET:") + rtc.now().toString(time_format));
  }
  serialPOST("REQUEST_VALUES");
  timeRequestTimer = millis();
}

void loop() {
  if (ESPSerial.available() > 0) {
    String msg = serialGET();
    
    if (msg.startsWith("FAIL")) {
      weAreFucked();
    } else if (msg == "PROVIDE_VALUES") {
      std::array<uint32_t, 512> values{};
      parseValues(values, msg.substring(15).c_str());
      Serial1.println("Предыдущие времена включения:");
      for (auto& value : values) {
        char time[] = "DDD, DD MMM YYYY hh:mm:ss";
        DateTime(value).toString(time);
        Serial1.println(time);
      }
    }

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

  if (millis() - timeRequestTimer >= 600000) {
    timeRequestTimer = millis();
    serialPOST("REQUEST_VALUES");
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

void parseValues(std::array<uint32_t, 512>& values, std::string_view values_str) {
  size_t count = 0;
  size_t start = 0;

  while (start < values_str.size()) {
    size_t end = values_str.find(':', start);
    std::string_view token = (end == std::string_view::npos) ? values_str.substr(start) : values_str.substr(start, end - start);

    uint32_t value = 0;
    if (auto [ptr, error] = std::from_chars(token.data(), token.data() + token.size(), value); error == std::errc{} && ptr == token.data() + token.size()) {
      // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
      values[count++ % values.size()] = value;
    }

    if (end == std::string_view::npos) {
      break;
    }

    start = end + 1;
  }

  if (count > values.size()) {
    std::rotate(values.begin(), values.begin() + (count % values.size()), values.end());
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
  if (!isBootLogDone) {
    if (msg == "POST:BOOTLOG_DONE") {
      isBootLogDone = true;
    }
    return "";
  }
  if (msg.startsWith("GET:") || msg.startsWith("DEBUG:")) {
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

void weAreFucked() {
  while (true) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);
    delay(500);
  }
}
