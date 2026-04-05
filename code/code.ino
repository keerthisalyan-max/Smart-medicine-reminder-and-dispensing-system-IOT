#include <Wire.h>
#include "RTClib.h"
#include <Servo.h>

RTC_DS3231 rtc;

// LEDs & buzzer
int led1 = 3;
int led2 = 4;
int buzzer = 8;

// Button
int buttonPin = 1;
bool lastButtonState = HIGH;

// Servos
Servo servo1;
Servo servo2;
int servoPin1 = 6;
int servoPin2 = 7;

// Alert flags
bool alertActive = false;
bool med1Triggered = false;
bool med2Triggered = false;

// Medicine times
int med1Hour, med1Minute;
int med2Hour, med2Minute;

// Non-blocking timing
unsigned long lastCheckTime = 0;
const unsigned long checkInterval = 1000;

void setup() {
  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);

  servo1.attach(servoPin1);
  servo2.attach(servoPin2);

  servo1.write(0);   // box closed
  servo2.write(0);

  Serial.begin(9600);

  if (!rtc.begin()) {
    Serial.println("RTC not found!");
    while (1);
  }

  DateTime now = rtc.now();

  // -------- TEST TIMES --------
  // Med-1 after 1 minute
  med1Hour = now.hour();
  med1Minute = now.minute() + 1;
  if (med1Minute >= 60) {
    med1Minute -= 60;
    med1Hour = (med1Hour + 1) % 24;
  }

  // Med-2 after 2 minutes
  med2Hour = now.hour();
  med2Minute = now.minute() + 2;
  if (med2Minute >= 60) {
    med2Minute -= 60;
    med2Hour = (med2Hour + 1) % 24;
  }

  Serial.print("Med-1 Time: ");
  Serial.print(med1Hour); Serial.print(":"); Serial.println(med1Minute);

  Serial.print("Med-2 Time: ");
  Serial.print(med2Hour); Serial.print(":"); Serial.println(med2Minute);
}

void loop() {
  unsigned long currentMillis = millis();

  // -------- BUTTON (FAST RESPONSE) --------
  bool currentButtonState = digitalRead(buttonPin);

  if (lastButtonState == HIGH && currentButtonState == LOW && alertActive) {
    alertActive = false;

    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(buzzer, LOW);

    servo1.write(0);   // close box
    servo2.write(0);

    delay(200); // debounce
  }
  lastButtonState = currentButtonState;

  // -------- RTC CHECK --------
  if (currentMillis - lastCheckTime >= checkInterval) {
    lastCheckTime = currentMillis;
    DateTime now = rtc.now();

    // ---- MED-1 ----
    if (!med1Triggered &&
        now.hour() == med1Hour &&
        now.minute() == med1Minute) {

      alertActive = true;
      med1Triggered = true;

      digitalWrite(led1, HIGH);
      digitalWrite(buzzer, HIGH);
      servo1.write(90);   // open box
    }

    // ---- MED-2 ----
    if (!med2Triggered &&
        now.hour() == med2Hour &&
        now.minute() == med2Minute) {

      alertActive = true;
      med2Triggered = true;

      digitalWrite(led2, HIGH);
      digitalWrite(buzzer, HIGH);
      servo2.write(90);   // open box
    }
  }
}
