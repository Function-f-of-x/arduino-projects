#include <Arduino.h>

void sendCommand(uint8_t cmd);
void sendData(uint8_t data);
void setWindow(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);
void fillWithColor(uint8_t b1, uint8_t b2);

#include <SPI.h>

#define TFT_CS PA4
#define TFT_DC PA3
#define TFT_RST PA2

void sendCommand(uint8_t cmd) {
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(TFT_CS, HIGH);
}

void sendData(uint8_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(data);
  digitalWrite(TFT_CS, HIGH);
}

void setWindow(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
  sendCommand(0x2A);
  sendData(0x00);
  sendData(x0);
  sendData(0x00);
  sendData(x1);

  sendCommand(0x2B);
  sendData(0x00);
  sendData(y0);
  sendData(0x00);
  sendData(y1);

  sendCommand(0x2C);
}

void fillWithColor(uint8_t b1, uint8_t b2) {
  setWindow(0, 0, 127, 159);
  digitalWrite(TFT_CS, LOW);
  digitalWrite(TFT_DC, HIGH);
  for (int i = 0; i < 20480; i++) {
    SPI.transfer(b1);
    SPI.transfer(b2);
  }
  digitalWrite(TFT_CS, HIGH);
}

void setup() {
  Serial.begin(115200);
  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_RST, OUTPUT);

  digitalWrite(TFT_RST, HIGH);
  delay(10);
  digitalWrite(TFT_RST, LOW);
  delay(10);
  digitalWrite(TFT_RST, HIGH);
  delay(120);

  SPI.begin();
  SPI.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0));

  sendCommand(0x11);
  delay(150);

  sendCommand(0x3A);
  sendData(0x05);

  sendCommand(0x29);
}

void loop() {
  fillWithColor(0xF8, 0x00);
  delay(500);

  fillWithColor(0x07, 0xE0);
  delay(500);

  fillWithColor(0x00, 0x1F);
  delay(500);
}

