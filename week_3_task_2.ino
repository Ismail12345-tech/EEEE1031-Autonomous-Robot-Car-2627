#include <Wire.h>
#include <LiquidCrystal.h>

// LCD Keypad Shield pins: RS, EN, D4, D5, D6, D7
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// L298N Motor Driver pins
const int ENA = 3;
const int IN1 = 2;
const int IN2 = 12;
const int IN3 = A3;
const int IN4 = 13;
const int ENB = 11;

// Motor speeds (0 - 255)
const int BASE_SPEED = 255; // Max speed required to climb the ramp
const int LEFT_TRIM  = 0;
const int RIGHT_TRIM = 0;
const int SPIN_SPEED = 140; // Controlled speed for the 360° turn

// MPU-6050 I2C address (SDA -> A4, SCL -> A5)
const uint8_t MPU_ADDR = 0x68;

// Gyro Z bias (calibrated at startup while stationary)
float gyroZBias = 0.0;

// Ramp state machine
enum RampState {
  DRIVE_STRAIGHT,
  CLIMBING_RAMP,
  FLAT_TOP_RUN,
  FLAT_TOP_WAIT,
  FLAT_TOP_SPIN,
  DESCENDING_RAMP
};

RampState state = DRIVE_STRAIGHT;
float currentYaw = 0.0;
float latchedRampAngle = 0.0; // Fixed positive ramp angle shown during ramp sequence
unsigned long lastMicros = 0;
unsigned long stateTimer = 0;
unsigned long climbStartTime = 0;

// Ramp tilt thresholds (in degrees, measured by the accelerometer)
const float CLIMB_PITCH_DEG = -10.0; // Ramp detected at -10.0 deg and below
const float FLAT_PITCH_DEG  = 3.5;   // Level flat-top band (-3.5 to +3.5 deg)
const unsigned long FLAT_TOP_ROLL_MS = 200; // Drive 0.2s onto flat top before stopping

void setMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  // Left motor (reversed polarity so positive values drive forward)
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

  // Right motor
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

void driveStraight() {
  setMotors(BASE_SPEED + LEFT_TRIM, BASE_SPEED + RIGHT_TRIM);
}

void stopMotors() {
  setMotors(0, 0);
}

void wakeMPU6050() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); // PWR_MGMT_1
  Wire.write(0x00); // Wake up
  Wire.endTransmission(true);
  delay(0);
}

void readMPU6050(float &pitchDeg, float &gyroZDps) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); // ACCEL_XOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)14, true);

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read(); // Skip temperature
  Wire.read(); Wire.read(); // GX
  Wire.read(); Wire.read(); // GY
  int16_t gz = (Wire.read() << 8) | Wire.read();

  float fax = ax / 16384.0;
  float fay = ay / 16384.0;
  float faz = az / 16384.0;

  // Tilt angle from accelerometer; yaw rotation rate from gyroscope
  pitchDeg = atan2(fax, sqrt(fay * fay + faz * faz)) * 180.0 / PI;
  gyroZDps = (gz / 131.0) - gyroZBias;
}

void calibrateGyroZ() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Calibrating Gyro");
  lcd.setCursor(0, 1);
  lcd.print("Keep car still..");

  long sum = 0;
  const int samples = 400;
  for (int i = 0; i < samples; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x47); // GYRO_ZOUT_H
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, (uint8_t)2, true);
    int16_t gz = (Wire.read() << 8) | Wire.read();
    sum += gz;
    delay(3);
  }
  gyroZBias = (sum / (float)samples) / 131.0;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Gyro Ready!");
  delay(700);
}

// Always shows positive angle on display; fixed during ramp sequence
void displayStatus(const char* modeText, float angleDeg, const char* extraTag, float extraVal) {
  char line1[17];
  char line2[17];
  char angleBuf[8];
  char extraBuf[8];

  float positiveAngle = abs(angleDeg);
  dtostrf(positiveAngle, 4, 1, angleBuf);
  snprintf(line1, sizeof(line1), "%-10sA:%5s", modeText, angleBuf);

  if (extraTag != nullptr && extraTag[0] != '\0') {
    dtostrf(extraVal, 4, 1, extraBuf);
    snprintf(line2, sizeof(line2), "%s:%5s", extraTag, extraBuf);
  } else {
    snprintf(line2, sizeof(line2), "Angle: %5s deg", angleBuf);
  }

  lcd.setCursor(0, 0);
  lcd.print("                ");
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);
  stopMotors();

  lcd.begin(16, 2);
  Wire.begin();
  wakeMPU6050();
  calibrateGyroZ();
  lastMicros = micros();
}

void loop() {
  unsigned long now = micros();
  float dt = (now - lastMicros) / 1000000.0;
  lastMicros = now;
  if (dt <= 0.0 || dt > 0.2) dt = 0.01;

  float pitchDeg = 0.0;
  float gyroZDps = 0.0;
  readMPU6050(pitchDeg, gyroZDps);

  if (abs(gyroZDps) < 0.8) {
    gyroZDps = 0.0;
  }

  switch (state) {
    case DRIVE_STRAIGHT:
      driveStraight();
      displayStatus("Straight", pitchDeg, "", 0.0);
      if (pitchDeg <= CLIMB_PITCH_DEG) {
        latchedRampAngle = abs(pitchDeg);
        state = CLIMBING_RAMP;
        climbStartTime = millis();
      }
      break;

    case CLIMBING_RAMP:
      driveStraight();
      if (abs(pitchDeg) > latchedRampAngle) {
        latchedRampAngle = abs(pitchDeg);
      }
      displayStatus("Climb", latchedRampAngle, "", 0.0);
      if (pitchDeg <= CLIMB_PITCH_DEG) {
        // Still climbing or on ramp incline
      } else if (abs(pitchDeg) <= FLAT_PITCH_DEG) {
        // Reached level ground: move forward for 0.2s onto flat top if sustained on ramp >= 400 ms
        if (millis() - climbStartTime >= 400) {
          stateTimer = millis();
          state = FLAT_TOP_RUN;
        } else {
          state = DRIVE_STRAIGHT;
        }
      } else if (pitchDeg > FLAT_PITCH_DEG) {
        state = DRIVE_STRAIGHT;
      }
      break;

    case FLAT_TOP_RUN:
      driveStraight();
      displayStatus("Top Roll", latchedRampAngle, "", 0.0);
      if (millis() - stateTimer >= FLAT_TOP_ROLL_MS) {
        stopMotors();
        stateTimer = millis();
        state = FLAT_TOP_WAIT;
      }
      break;

    case FLAT_TOP_WAIT: {
      stopMotors();
      unsigned long elapsed = millis() - stateTimer;
      float remainingSec = max(0.0f, (4000.0f - elapsed) / 1000.0f);
      displayStatus("Wait Top", latchedRampAngle, "Left(s)", remainingSec);
      if (elapsed >= 4000) {
        currentYaw = 0.0;
        lastMicros = micros();
        state = FLAT_TOP_SPIN;
      }
      break;
    }

    case FLAT_TOP_SPIN:
      currentYaw += gyroZDps * dt;
      setMotors(SPIN_SPEED, -SPIN_SPEED);
      displayStatus("Spin 360", latchedRampAngle, "Yaw", abs(currentYaw));
      if (abs(currentYaw) >= 348.0) { // Compensates for inertia to stop close to 360°
        stopMotors();
        delay(300);
        state = DESCENDING_RAMP;
        stateTimer = millis();
      }
      break;

    case DESCENDING_RAMP:
      driveStraight();
      displayStatus("Descend", latchedRampAngle, "", 0.0);
      if ((millis() - stateTimer > 800) && (abs(pitchDeg) <= FLAT_PITCH_DEG)) {
        state = DRIVE_STRAIGHT;
      }
      break;
  }
}