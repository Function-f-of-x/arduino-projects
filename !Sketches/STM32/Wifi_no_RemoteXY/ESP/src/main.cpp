#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <index.h>
#include <secrets.h>

void serialPOST(String msg);
String serialGET();
void handleRoot();
void handleToggle();
void handleStatus();

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

ESP8266WebServer server(80);
bool ledState = false;
bool stmConnected = false;
unsigned long lastSyncAttempt = 0;
unsigned long lastPingSent = 0;
bool waitingForPong = false;

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    serialPOST("CONNECTING");
    if (Serial.available()) {
      serialGET();
    }
    delay(500);
  }
  serialPOST("READY:" + WiFi.localIP().toString());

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
    } else if (msg == "PONG") {
      waitingForPong = false;
      stmConnected = true;
    }
  }

  if (millis() - lastSyncAttempt > 1000) {
    lastSyncAttempt = millis();
    if (!waitingForPong) {
      serialPOST("PING");
      waitingForPong = true;
      lastPingSent = millis();
    } else if (millis() - lastPingSent > 3000) {
      stmConnected = false;
      waitingForPong = false;
    }
  }
}

void serialPOST(String msg) {
  Serial.println("POST:" + msg);
}

String serialGET() {
  String msg = Serial.readStringUntil('\n');
  if (msg.startsWith("GET:")) {
    return "";
  }
  msg.replace("POST:", "");
  msg.trim();
  Serial.println("GET:" + msg);
  return msg;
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