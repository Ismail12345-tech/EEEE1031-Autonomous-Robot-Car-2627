#include <SoftwareSerial.h>

// Bluetooth HC-05 pins (A1 = Arduino RX <- HC-05 TXD, A2 = Arduino TX -> Voltage Divider -> HC-05 RXD)
const int BT_RX_PIN = A1;
const int BT_TX_PIN = A2;
SoftwareSerial btSerial(BT_RX_PIN, BT_TX_PIN);

// Ultrasonic sensor pins
const int TRIG_PIN = 2;
const int ECHO_PIN = 1;

// Motor driver pins
const int ENA = 3;
const int IN1 = A4;
const int IN2 = A5;
const int IN3 = 13;
const int IN4 = 12;
const int ENB = 11;

// Speeds (0 - 255) and safety distance
const int DRIVE_SPEED = 160;
const int TURN_SPEED  = 150;
const float STOP_DISTANCE_CM = 15.0;
const bool USE_OBSTACLE_SAFETY = true; // Set to false if you want pure manual override

char currentCommand = 'S';

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 38000);
  if (duration == 0) {
    return 400.0;
  }
  return (0.034 * duration) / 2.0;
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveForward(int speedVal) {
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void moveBackward(int speedVal) {
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnLeft(int speedVal) {
  // Left wheels reverse/slow, right wheels forward (adjust if reversed on your chassis)
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnRight(int speedVal) {
  // Left wheels forward, right wheels reverse/slow (adjust if reversed on your chassis)
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void executeCommand(char cmd) {
  switch (cmd) {
    case 'F':
      if (USE_OBSTACLE_SAFETY) {
        float dist = readDistanceCm();
        if (dist > 0 && dist < STOP_DISTANCE_CM) {
          stopMotors();
          break;
        }
      }
      moveForward(DRIVE_SPEED);
      break;

    case 'B':
      moveBackward(DRIVE_SPEED);
      break;

    case 'L':
      turnLeft(TURN_SPEED);
      break;

    case 'R':
      turnRight(TURN_SPEED);
      break;

    case 'S':
    default:
      stopMotors();
      break;
  }
}

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  stopMotors();

  // Default HC-05 baud rate is typically 9600
  btSerial.begin(9600);
}

void loop() {
  while (btSerial.available() > 0) {
    char incoming = btSerial.read();
    // Ignore carriage return / newline characters from terminal/controller modes
    if (incoming == '\r' || incoming == '\n') {
      continue;
    }
    currentCommand = toupper(incoming);
  }

  executeCommand(currentCommand);

  // If moving forward with safety enabled, keep checking distance
  if (currentCommand == 'F' && USE_OBSTACLE_SAFETY) {
    float dist = readDistanceCm();
    if (dist > 0 && dist < STOP_DISTANCE_CM) {
      stopMotors();
    }
  }

  delay(20);
}