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

// Obstacle threshold (cm) and forward speed (0 - 255)
const float STOP_DISTANCE_CM = 20.0;
const int DRIVE_SPEED = 160;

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
}

float readDistanceCm() {
  // Send a 10 us HIGH pulse on Trig
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure Echo HIGH time (38 ms timeout when nothing is in range)
  long duration = pulseIn(ECHO_PIN, HIGH, 38000);
  if (duration == 0) {
    return 400.0; // Max range fallback if no echo received
  }

  // Distance = (speed of sound * time) / 2, with speed = 0.034 cm/us
  return (0.034 * duration) / 2.0;
}

void moveForward(int speedVal) {
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void loop() {
  float distance = readDistanceCm();

  if (distance > 0 && distance < STOP_DISTANCE_CM) {
    stopMotors();
  } else {
    moveForward(DRIVE_SPEED);
  }

  delay(50);
}