// Week 2 - line following with 2 IR sensors (L298N + Arduino Uno)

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

// Final values from trial and error (Table 3)
const int BASE_SPEED    = 90;
const int TURN_SPEED    = 200;   // wheel on the turning side
const int REVERSE_SPEED = 210;   // other wheel runs in reverse (-210)
const int TURN_DELAY    = 180;   // ms

const int THRESHOLD = 500;       // above this value the sensor sees black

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
}

void loop() {
  bool leftBlack  = analogRead(IR_LEFT)  > THRESHOLD;
  bool rightBlack = analogRead(IR_RIGHT) > THRESHOLD;

  if (leftBlack && rightBlack) {
    // both sensors on the black stop line at the end of the track
    stopMotors();
    while (true) {}
  } else if (rightBlack) {
    // line is going right: left wheel forward, right wheel reverse
    setMotors(TURN_SPEED, -REVERSE_SPEED);
    delay(TURN_DELAY);
  } else if (leftBlack) {
    // line is going left: right wheel forward, left wheel reverse
    setMotors(-REVERSE_SPEED, TURN_SPEED);
    delay(TURN_DELAY);
  } else {
    // both sensors on white, go straight
    setMotors(BASE_SPEED, BASE_SPEED);
  }
}