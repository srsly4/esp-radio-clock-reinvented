/*
  Blink

  Turns an LED on for one second, then off for one second, repeatedly.

  Most Arduinos have an on-board LED you can control. On the UNO, MEGA and ZERO
  it is attached to digital pin 13, on MKR1000 on pin 6. LED_BUILTIN is set to
  the correct LED pin independent of which board is used.
  If you want to know what pin the on-board LED is connected to on your Arduino
  model, check the Technical Specs of your board at:
  https://www.arduino.cc/en/Main/Products

  modified 8 May 2014
  by Scott Fitzgerald
  modified 2 Sep 2016
  by Arturo Guadalupi
  modified 8 Sep 2016
  by Colby Newman

  This example code is in the public domain.

  https://www.arduino.cc/en/Tutorial/BuiltInExamples/Blink
*/

#include <Arduino.h>
#include <debounce.h>
#include <RotaryEncoder.h>

#define PIN_ALARM 7
#define PIN_TIME 6
#define PIN_MINUTE 5
#define PIN_HOUR 4
#define PIN_SLEEP 3
#define PIN_SNOOZE 2

#define PIN_ENCODER_A 11
#define PIN_ENCODER_B 10
#define PIN_MUTE 12

#define DEBOUNCE_TIME 10

static void buttonHandler(uint8_t btnId, uint8_t btnState) {
  if (btnState == BTN_PRESSED) {
    switch (btnId) {
      case PIN_ALARM:
        Serial.write(0x20);
        break;
      case PIN_SLEEP:
        Serial.write(0x21);
        break;
      case PIN_TIME:
        Serial.write(0x22);
        break;
      case PIN_HOUR:
        Serial.write(0x23);
        break;
      case PIN_MINUTE:
        Serial.write(0x24);
        break;
      case PIN_SNOOZE:
        Serial.write(0x25);
        break;
      case PIN_MUTE:
        Serial.write(0x30);
        break;
    }
  }
}

static Button alarmButton(PIN_ALARM, buttonHandler);
static Button timeButton(PIN_TIME, buttonHandler);
static Button minuteButton(PIN_MINUTE, buttonHandler);
static Button hourButton(PIN_HOUR, buttonHandler);
static Button sleepButton(PIN_SLEEP, buttonHandler);
static Button snoozeButton(PIN_SNOOZE, buttonHandler);
static Button muteButton(PIN_MUTE, buttonHandler);

// the setup function runs once when you press reset or power the board
void setup() {
  Serial.begin(9600);
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(13, OUTPUT);

  pinMode(PIN_ALARM, INPUT_PULLUP);
  pinMode(PIN_TIME, INPUT_PULLUP);
  pinMode(PIN_MINUTE, INPUT_PULLUP);
  pinMode(PIN_HOUR, INPUT_PULLUP);
  pinMode(PIN_SLEEP, INPUT_PULLUP);
  pinMode(PIN_SNOOZE, INPUT_PULLUP);
  pinMode(PIN_MUTE, INPUT_PULLUP);
}

static void pollButtons() {
  alarmButton.update(digitalRead(PIN_ALARM));
  timeButton.update(digitalRead(PIN_TIME));
  minuteButton.update(digitalRead(PIN_MINUTE));
  hourButton.update(digitalRead(PIN_HOUR));
  sleepButton.update(digitalRead(PIN_SLEEP));
  snoozeButton.update(digitalRead(PIN_SNOOZE));
  muteButton.update(digitalRead(PIN_MUTE));
}


RotaryEncoder encoder(PIN_ENCODER_A, PIN_ENCODER_B, RotaryEncoder::LatchMode::TWO03);

static int pos = 0;
static void pollEncoderButtons() {
  encoder.tick();
  int newPos = encoder.getPosition();
  if (pos != newPos) {
    if ((int)(encoder.getDirection()) > 0) {
      Serial.write(0x32);
    } else {
      Serial.write(0x31);
    }
    pos = newPos;
  }
}

unsigned long lastDebounceTime = 0;

// the loop function runs over and over again forever
void loop() {
  pollEncoderButtons();
  if ((millis() - lastDebounceTime) > DEBOUNCE_TIME) {
    pollButtons();
    lastDebounceTime = millis();
  }
}
