#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>
#include <index.h>
#include <secrets.h>

#define DEBUG_MODE

void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
void handleRoot();
bool scanNetworks();
void serialPOST(String msg);
String serialGET();
void serialDEBUG(String msg);

unsigned long connectionTimer;
unsigned long checkTimer;
unsigned long waitTimer;

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

ESP8266WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

bool isWaiting = false;
bool isNormalMode = false;
bool ledState = false;
bool stmConnected = false;

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n");  // to divide 74880 baud bootlog garbage from the actual communication

  WiFi.mode(WIFI_STA);
  isNormalMode = scanNetworks();
  if (isNormalMode) {
    WiFi.begin(ssid, password);
    connectionTimer = millis();
    while (WiFi.status() != WL_CONNECTED) {
      if (Serial.available()) {
        serialGET();
      }
      if (millis() - connectionTimer >= 60000) {
        isNormalMode = false;
        break;
      }
    }
  }
  if (!isNormalMode) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("STM32", password);
  }

  serialPOST("READY:" + isNormalMode ? WiFi.localIP().toString() : WiFi.softAPIP().toString());

  server.on("/", handleRoot);
  server.begin();

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
}

void loop() {
  server.handleClient();
  webSocket.loop();

  if (Serial.available()) {
    String msg = serialGET();
    if (msg == "ON" || msg == "OFF") {
      ledState = msg == "ON" ? true : false;

      JsonDocument json;

      json["serverCommand"] = "toggle";
      json["state"] = (int)ledState;

      String data;
      serializeJson(json, data);

      webSocket.broadcastTXT(data);
    }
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

void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED: {
      serialDEBUG("WS:CLIENT_DISCONNECTED:" + num);
      break;
    }
    case WStype_CONNECTED: {
      serialDEBUG("WS:CLIENT_CONNECTED:" + String(num) + ":" + webSocket.remoteIP(num).toString() + (char*)payload /* documentation says that it's url, probably /ws so it looks like WS:CLIENT_CONNECTED:3:192.168.0.34/ws */);
      JsonDocument json;

      json["serverCommand"] = "toggle";
      json["state"] = (int)ledState;

      String data;
      serializeJson(json, data);

      webSocket.sendTXT(num, data);
      break;
    }
    case WStype_TEXT: {
      JsonDocument json;
      if (deserializeJson(json, payload /* this IS null terminated */)) {
        serialDEBUG("WS:JSON_PARSING_ERROR");
        break;
      }

      String command = json["clientCommand"];
      if (command == "toggle") {
        int state = json["state"].isNull() ? !ledState : json["state"];
        ledState = state;
        if (ledState) {
          serialPOST("ON");
        } else {
          serialPOST("OFF");
        }
        break;
      } else if (command == "requestStatus") {
        JsonDocument json;

        json["serverCommand"] = "responseStatus";
        json["stmConnected"] = stmConnected;
        json["state"] = (int)ledState;

        String data;
        serializeJson(json, data);
        webSocket.sendTXT(num, data);
      }
    }
    default: {
      break;
    }
  }
}

void handleRoot() {
  server.send_P(200, "text/html", mainPage);
}

bool scanNetworks() {
  int networkCount = WiFi.scanNetworks();
  String ssidList = "";

  if (networkCount == 0) {
    return false;
  } else {
    for (int i = 0; i < networkCount; ++i) {
      ssidList += WiFi.SSID(i);
      ssidList += ":";
    }
  }

  ssidList.remove(ssidList.length() - 1);
  serialDEBUG("WIFI:LIST:" + ssidList);

  if (ssidList.indexOf(ssid) != -1) {
    return true;
  } else {
    return false;
  }
}

void serialPOST(String msg) {
  Serial.println("POST:" + msg);
}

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

void serialDEBUG(String msg) {
#ifndef DEBUG_MODE
  return;
#endif

  Serial.println("DEBUG:" + msg);
}
