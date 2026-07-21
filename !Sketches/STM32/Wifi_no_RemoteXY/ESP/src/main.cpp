#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <index.h>
#include <secrets.h>

void serialPOST(String msg);
String serialGET();
bool scanNetworks();
void handleRoot();
void handleToggle();
void handleStatus();

unsigned long connectionTimer;
unsigned long checkTimer;
unsigned long waitTimer;

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

ESP8266WebServer server(80);

bool isWaiting = false;
bool isNormalMode = false;
bool ledState = false;
bool stmConnected = false;

void setup() {
  Serial.begin(115200);
  Serial.println("\n");  // to divide 74880 baud bootlog garbage from communication

  WiFi.mode(WIFI_STA);
  isNormalMode = scanNetworks();
  if (isNormalMode) {
    WiFi.begin(ssid, password);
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
  server.on("/toggle", handleToggle);
  server.on("/status", handleStatus);
  server.begin();
}

void loop() {
  server.handleClient();

  if (Serial.available()) {
    String msg = serialGET();
    if (msg == "ON") {
      ledState = true;
      stmConnected = true;
    } else if (msg == "OFF") {
      ledState = false;
      stmConnected = true;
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

void serialPOST(String msg) {
  Serial.println("POST:" + msg);
}

String serialGET() {
  checkTimer = millis();
  isWaiting = false;
  stmConnected = true;
  String msg = Serial.readStringUntil('\n');
  if (msg.startsWith("GET:")) {
    return "";
  }
  msg.replace("POST:", "");
  msg.trim();
  Serial.println("GET:" + msg);
  return msg;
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
  serialPOST("LIST:" + ssidList);

  if (ssidList.indexOf(ssid) != -1) {
    return true;
  } else {
    return false;
  }
}

void handleRoot() {
  server.send_P(200, "text/html", mainPage);
}

void handleToggle() {
  String state = server.arg("state");
  ledState = (state == "1");
  if (ledState) {
    serialPOST("ON");
  } else {
    serialPOST("OFF");
  }
  String json = "{\"state\":" + String(ledState ? 1 : 0) + ",\"message\":\"Отправлено\"}";
  server.send(200, "application/json", json);
}

void handleStatus() {
  String json = "{\"state\":" + String(ledState ? 1 : 0) + ",\"stmConnected\":" + String(stmConnected ? "true" : "false") + "}";
  server.send(200, "application/json", json);
}
