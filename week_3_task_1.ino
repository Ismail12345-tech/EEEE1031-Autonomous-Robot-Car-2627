// Week 3 Task I - line following, stop 3 s after 40 cm, distance and time on LCD
#include <LiquidCrystal.h>

// LCD keypad shield pins: RS, EN, D4, D5, D6, D7
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// Motor driver pins
const int ENA = 3;
const int ENB = 11;
const int IN1 = A1;
const int IN2 = A2;
const int IN3 = 13;
const int IN4 = 12;

// IR sensors (wired left = A4, right = A5, swapped here in the code)
const int IR_LEFT  = A5;
const int IR_RIGHT = A4;

// Wheel encoder (interrupt pin)
const int ENCODER_PIN = 2;
const float WHEEL_DIAMETER_CM = 6.5;
const int   PULSES_PER_REV    = 20;
const float CM_PER_PULSE = 3.1416 * WHEEL_DIAMETER_CM / PULSES_PER_REV;

// Line following values from Week 2 (Table 3)
const int BASE_SPEED    = 90;
const int TURN_SPEED    = 200;
const int REVERSE_SPEED = 210;
const int TURN_DELAY    = 180;   // ms
const int THRESHOLD     = 500;   // above this value the sensor sees black

// Task I settings (even group)
const float STOP_AT_CM = 40.0;
const unsigned long STOP_TIME_MS = 3000;

volatile unsigned long pulseCount = 0;
bool stoppedOnce = false;
unsigned long startTime = 0;
unsigned long lastLcdUpdate = 0;

void countPulse() {
  pulseCount++;
}

float getDistanceCm() {
  noInterrupts();
  unsigned long p = pulseCount;
  interrupts();
  return p * CM_PER_PULSE;
}

void showLcd(float distCm, unsigned long timeMs) {
  lcd.setCursor(0, 0);
  lcd.print("Time: ");
  lcd.print(timeMs / 1000.0, 1);
  lcd.print(" s    ");
  lcd.setCursor(0, 1);
  lcd.print("Dist: ");
  lcd.print(distCm, 1);
  lcd.print(" cm   ");
}

void setMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  // Left motor (ENA, IN1, IN2)
  if (leftSpeed > 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, leftSpeed);
  } else if (leftSpeed < 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, -leftSpeed);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
  }

  // Right motor (ENB, IN3, IN4)
  if (rightSpeed > 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENB, rightSpeed);
  } else if (rightSpeed < 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, -rightSpeed);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, 0);
  }
}

void stopMotors() {
  setMotors(0, 0);
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopMotors();

  pinMode(ENCODER_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN), countPulse, RISING);

  lcd.begin(16, 2);
  startTime = millis();
}

void loop() {
  float distCm = getDistanceCm();
  unsigned long elapsed = millis() - startTime;

  // update the LCD every 200 ms so it does not flicker
  if (millis() - lastLcdUpdate >= 200) {
    lastLcdUpdate = millis();
    showLcd(distCm, elapsed);
  }

  // stop for 3 seconds once, after 40 cm
  if (!stoppedOnce && distCm >= STOP_AT_CM) {
    stopMotors();
    showLcd(distCm, elapsed);
    delay(STOP_TIME_MS);
    stoppedOnce = true;
    return;
  }

  bool leftBlack  = analogRead(IR_LEFT)  > THRESHOLD;
  bool rightBlack = analogRead(IR_RIGHT) > THRESHOLD;

  if (leftBlack && rightBlack) {
    // black stop line at the end of the track, show the final time and distance
    stopMotors();
    showLcd(getDistanceCm(), millis() - startTime);
    while (true) {}
  } else if (rightBlack) {
    setMotors(TURN_SPEED, -REVERSE_SPEED);
    delay(TURN_DELAY);
  } else if (leftBlack) {
    setMotors(-REVERSE_SPEED, TURN_SPEED);
    delay(TURN_DELAY);
  } else {
    setMotors(BASE_SPEED, BASE_SPEED);
  }
}