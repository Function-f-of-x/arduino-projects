#include <Arduino.h>

void drawUI(int passedTime, int fullTime, bool isPressed);

#include <U8g2lib.h>
#include <Wire.h>

#define BUTTON_PIN PA0
#define RELAY_PIN PB0
#define BUZZER_PIN PA8
#define SCL_PIN PB6
#define SDA_PIN PB7
#define PRESSED (currentState == !HIGH && lastState == !LOW)
#define RELEASED (currentState == !LOW && lastState == !HIGH)

const int8_t sin_table[60] = {
    0, 10, 20, 31, 41, 50, 59, 67, 74, 81, 87, 92, 95, 98, 99, 100, 99, 98, 95, 92,
    87, 81, 74, 67, 59, 50, 41, 31, 20, 10, 0, -10, -20, -31, -41, -50, -59, -67, -74, -81,
    -87, -92, -95, -98, -99, -100, -99, -98, -95, -92, -87, -81, -74, -67, -59, -50, -41, -31, -20, -10};

const int8_t cos_table[60] = {
    100, 99, 98, 95, 92, 87, 81, 74, 67, 59, 50, 41, 31, 20, 10, 0, -10, -20, -31, -41,
    -50, -59, -67, -74, -81, -87, -92, -95, -98, -99, -100, -99, -98, -95, -92, -87, -81, -74, -67, -59,
    -50, -41, -31, -20, -10, 0, 10, 20, 31, 41, 50, 59, 67, 74, 81, 87, 92, 95, 98, 99};

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /*reset=*/U8X8_PIN_NONE);

unsigned long t;
unsigned long t2;
unsigned long t3;

int counter = 0;
int timer = 0;
bool isLedOn = false;
bool isDone = false;
bool currentState = !LOW;
bool lastState = !LOW;
bool displayInitSuccess;

void setup() {
  Serial.begin(115200);
  displayInitSuccess = u8g2.begin();
  if (!displayInitSuccess) {
    Serial.println("SSD1306 Init Error");
  }
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, !LOW);
  pinMode(BUZZER_PIN, OUTPUT);
  u8g2.enableUTF8Print();
}

void loop() {
  currentState = digitalRead(BUTTON_PIN);
  if (PRESSED) {
    delay(50);
    t2 = millis();
    while (!(digitalRead(BUTTON_PIN) && []() -> bool {delay(50); return digitalRead(BUTTON_PIN); }())) {
      if (millis() - t2 >= 2000) {
        timer = 0;
        counter = -1;
        isLedOn = false;
        isDone = false;
        digitalWrite(RELAY_PIN, !LOW);
      }
      if (isDone) {
        drawUI(millis() - t3, 3000, true);
      } else {
        drawUI(millis() - t, timer, true);
      }
    }
    currentState = !LOW;
    switch (counter) {
      case -1:
        counter++;
        break;
      case 0:
        t = millis();
        isLedOn = true;
        digitalWrite(RELAY_PIN, !HIGH);
        tone(BUZZER_PIN, 500, 1000);
        timer = 30000;
        counter++;
        break;
      case 1:
        tone(BUZZER_PIN, 1000, 1000);
        timer = 60000;
        counter++;
        break;
      default:
        break;
    }
  }
  if (isLedOn && millis() - t >= timer) {
    t3 = millis();
    timer = 0;
    counter = 0;
    isLedOn = false;
    isDone = true;
    digitalWrite(RELAY_PIN, !LOW);
  }
  if (isDone && millis() - t3 >= 3000) {
    isDone = false;
  }
  if (isDone) {
    drawUI(millis() - t3, 3000, false);
  } else {
    drawUI(millis() - t, timer, false);
  }
  lastState = currentState;
}

void drawUI(int passedTime, int fullTime, bool isPressed) {
  if (!displayInitSuccess) {
    return;
  }
  u8g2.clearBuffer();
  u8g2.drawCircle(64, 37, 24);
  u8g2.drawFrame(61, 6, 7, 8);
  if (!isPressed) {
    u8g2.drawLine(75, 15, 77, 10);
    u8g2.drawLine(78, 17, 81, 12);
    u8g2.drawLine(77, 10, 81, 12);
  } else {
    u8g2.drawLine(75, 15, 76, 12);
    u8g2.drawLine(78, 17, 80, 14);
    u8g2.drawLine(76, 12, 80, 14);
    if (millis() - t2 <= 2000) {
      u8g2.drawArc(87, 12, 4, 64, (64 + ((millis() - t2 + 50) * 255L / 2000) % 256));
    }
  }
  if (isDone) {
    if (passedTime > (fullTime / 4)) {
      passedTime = (fullTime / 4);
    }
    int progress = (passedTime * 100) / (fullTime / 4);
    if (progress < 34) {
      int p = progress * 3;
      int x2 = 49 + (10 * p) / 100;
      int y2 = 40 + (10 * p) / 100;
      u8g2.drawLine(49, 40, x2, y2);
    } else {
      u8g2.drawLine(49, 40, 59, 50);
      int p = (progress - 34) * 100 / 66;
      int x2 = 59 + (20 * p) / 100;
      int y2 = 50 - (20 * p) / 100;
      u8g2.drawLine(59, 50, x2, y2);
    }
  } else if (!isLedOn) {
    u8g2.setFontPosCenter();
    u8g2.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2.drawUTF8(64 - (u8g2.getUTF8Width("ВЫКЛ") / 2), 38, "ВЫКЛ");
    u8g2.setFontPosBaseline();
  } else {
    u8g2.drawArc(64, 37, 19, 64, (64 - (passedTime * 255L / fullTime)) % 256);
    u8g2.drawLine(64, 37, 64 + (16 * sin_table[(millis() / 16) % 60]) / 100, 37 - (16 * cos_table[(millis() / 16) % 60]) / 100);
    u8g2.drawLine(64, 37, 64 + (8 * sin_table[(millis() / 64) % 60]) / 100, 37 - (8 * cos_table[(millis() / 64) % 60]) / 100);
    u8g2.setFontPosTop();
    u8g2.setFont(u8g2_font_logisoso54_tn);
    u8g2.drawStr(0, 5, String((((fullTime - passedTime) / 1000) / 10) % 10).c_str());
    u8g2.drawStr(95, 5, String(((fullTime - passedTime) / 1000) % 10).c_str());
  }
  u8g2.sendBuffer();
}


