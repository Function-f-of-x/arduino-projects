#include <Arduino.h>

#define buzzer 9

void setup() {
pinMode(buzzer, OUTPUT);
tone(buzzer, 261.63, 300);
delay(350);
tone(buzzer, 261.63, 100);
delay(150);
tone(buzzer, 293.66, 400);
delay(450);
tone(buzzer, 261.63, 400);
delay(450);
tone(buzzer, 349.23, 400);
delay(450);
tone(buzzer, 329.63, 800);
delay(850);
tone(buzzer, 261.63, 300);
delay(350);
tone(buzzer, 261.63, 100);
delay(150);
tone(buzzer, 293.66, 400);
delay(450);
tone(buzzer, 261.63, 400);
delay(450);
tone(buzzer, 392.00, 400);
delay(450);
tone(buzzer, 349.23, 800);
delay(850);
tone(buzzer, 261.63, 300);
delay(350);
tone(buzzer, 261.63, 100);
delay(150);
tone(buzzer, 523.25, 400);
delay(450);
tone(buzzer, 440.00, 400);
delay(450);
tone(buzzer, 349.23, 300);
delay(350);
tone(buzzer, 349.23, 100);
delay(150);
tone(buzzer, 329.63, 400);
delay(450);
tone(buzzer, 293.66, 400);
delay(450);
tone(buzzer, 466.16, 300);
delay(350);
tone(buzzer, 466.16, 100);
delay(150);
tone(buzzer, 440.00, 400);
delay(450);
tone(buzzer, 349.23, 400);
delay(450);
tone(buzzer, 392.00, 400);
delay(450);
tone(buzzer, 349.23, 400);
}

void loop() {

}


