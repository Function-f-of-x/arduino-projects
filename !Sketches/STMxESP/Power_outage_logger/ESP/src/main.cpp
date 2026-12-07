#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <WebSocketsServer.h>
#include <index.h>
#include <secrets.h>
#include <ctime>

#define DEBUG_MODE

String readValues();
void writeValue(int value);
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
void handleRoot();
bool scanNetworks();
void serialPOST(const String& msg);
String serialGET();
void serialDEBUG(const String& msg);
void weAreFucked();

unsigned long connectionTimer;
unsigned long checkTimer;
unsigned long waitTimer;

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

ESP8266WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

bool isWaiting = false;
bool isNormalMode = false;
bool stmConnected = false;
bool isNtpSynced = false;

void setup() {
  Serial.begin(115200);
  serialPOST("BOOTLOG_DONE"); // to divide 74880 baud bootlog garbage from the actual communication

  if (!LittleFS.begin()) {
    serialPOST("FAIL:LITTLEFS");
    weAreFucked();
  }

  // WiFi.mode(WIFI_STA);
  // isNormalMode = scanNetworks();
  // if (isNormalMode) {
  //   WiFi.begin(ssid, password);
  //   connectionTimer = millis();
  //   while (WiFi.status() != WL_CONNECTED) {
  //     if (Serial.available() != 0) {
  //       serialGET();
  //     }
  //     if (millis() - connectionTimer >= 60000) {
  //       isNormalMode = false;
  //       break;
  //     }
  //   }
  // }
  // if (!isNormalMode) {
  //   WiFi.mode(WIFI_AP);
  //   WiFi.softAP("STM32", password);
  // }

  // configTzTime("EET-2EEST,M3.5.0/3,M10.5.0/4", "pool.ntp.org", "ru.pool.ntp.org");
  // connectionTimer = millis();

  // settimeofday_cb([&]() -> void { isNtpSynced = true; });

  serialPOST("READY"); //+ (isNormalMode ? WiFi.localIP().toString() : WiFi.softAPIP().toString()));

  // server.on("/", handleRoot);
  // server.begin();

  // webSocket.begin();
  // webSocket.onEvent(webSocketEvent);
}

void loop() {
  // server.handleClient();
  // webSocket.loop();

  if (Serial.available() != 0) {
    String msg = serialGET();

    if (msg.startsWith("FAIL")) {
      weAreFucked();
    } else if (msg.startsWith("WRITE_VALUE:")) {
      writeValue(msg.substring(static_cast<unsigned int>(msg.indexOf(":")) + 1).toInt());
    } else if (msg == "REQUEST_VALUES") {
      serialPOST("PROVIDE_VALUES" + readValues());
    }

    // if (msg == "REQUEST_TIME") {
    //   if (!isNormalMode || millis() - connectionTimer >= 15000) {
    //     serialPOST("NTP_NOT_AVAILABLE");
    //   } else if (isNtpSynced) {
    //     serialPOST("PROVIDE_TIME:" + String(time(nullptr)));
    //   }
    // }
  }

  if (!isWaiting && millis() - checkTimer >= 1000) {
    serialPOST("CHECK");
    isWaiting = true;
    waitTimer = millis();
  }
  if (isWaiting && millis() - waitTimer >= 200) {
    stmConnected = false;
    isWaiting = false;
  }
}

String readValues() {
  File file = LittleFS.open("/data.json", "r");
  if (!file) {
    serialPOST("FAIL:CANNOT_OPEN_FILE");
    weAreFucked();
  }

  JsonDocument json;

  {
    auto json_error = deserializeJson(json, file);
    if (json_error) {
      serialDEBUG("WARNING:CORRUPT_JSON");
      file.close();
      return "";
    }
  }

  file.close();

  if (!json.is<JsonArray>()) {
    return "";
  }

  auto values = json.as<JsonArray>();

  String values_str;
  values_str.reserve(5632);
  for (const auto& value : values) {
    values_str += value.as<String>() += ":";
  }

  if (values_str.isEmpty()) {
    return "";
  }

  values_str.remove(values_str.length() - 1);

  return values_str;
}

void writeValue(int value) {
  File file = LittleFS.open("/data.json", "r");
  if (!file) {
    serialPOST("FAIL:CANNOT_OPEN_FILE");
    weAreFucked();
  }

  JsonDocument json;

  {
    auto json_error = deserializeJson(json, file);
    if (json_error) {
      serialDEBUG("WARNING:CORRUPT_JSON");
      json.clear();
    }
  }

  file.close();

  JsonArray values = json.is<JsonArray>() ? json.as<JsonArray>() : json.to<JsonArray>();

  values.add(value);

  file = LittleFS.open("/data.json", "w");

  if (!file) {
    serialPOST("FAIL:CANNOT_OPEN_FILE");
    weAreFucked();
  }

  serializeJson(json, file);
  file.close();
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, [[maybe_unused]] size_t length) {
  switch (type) {
  case WStype_DISCONNECTED: {
    serialDEBUG("WS:CLIENT_DISCONNECTED:" + String(num));
    break;
  }
  case WStype_CONNECTED: {
    serialDEBUG("WS:CLIENT_CONNECTED:" + String(num) + ":" + webSocket.remoteIP(num).toString() + (char*)payload);
    break;
  }
  case WStype_TEXT: {
    JsonDocument json;
    if (deserializeJson(json, payload)) {
      serialDEBUG("WS:JSON_PARSING_ERROR");
      break;
    }
  }
  default: {
    break;
  }
  }
}

void handleRoot() { server.send_P(200, "text/html", mainPage); }

bool scanNetworks() {
  int8_t networkCount = WiFi.scanNetworks();
  String ssidList = "";

  if (networkCount == 0) {
    return false;
  }
  for (uint8_t i = 0; i < networkCount; ++i) {
    ssidList += WiFi.SSID(i);
    ssidList += ":";
  }

  ssidList.remove(ssidList.length() - 1);
  serialDEBUG("WIFI:LIST:" + ssidList);

  return ssidList.indexOf(ssid) != -1;
}

void serialPOST(const String& msg) { Serial.println("POST:" + msg); }

String serialGET() {
  checkTimer = millis();
  isWaiting = false;
  stmConnected = true;
  String msg = Serial.readStringUntil('\n');
  if (msg.startsWith("GET:") || msg.startsWith("DEBUG:")) {
    return "";
  }
  msg.replace("POST:", "");
  msg.trim();
  Serial.println("GET:" + msg);
  return msg;
}

void serialDEBUG([[maybe_unused]] const String& msg) {
#ifndef DEBUG_MODE
  return;
#endif

  Serial.println("DEBUG:" + msg);
}

void weAreFucked() {
  while (true) {
  }
}
