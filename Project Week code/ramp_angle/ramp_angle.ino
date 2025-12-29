// Ramp climb + stop + 360° rotate (MPU6050 + L298N + I2C LCD)
// Assumes MPU6050 library that provides getAcceleration/getRotation (raw values).
#include <Wire.h>
#include <LiquidCrystal.h>
#include <MPU6050.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
MPU6050 mpu;

// Motor pins (adjust if your wiring differs)
#define ENA 3
#define ENB 11
#define IN1 12
#define IN2 A3
#define IN3 A2
#define IN4 A1

//MAx pitch
float maxPitch = -999.0;
static bool startedClimb = false;
bool reachedTop = false;

unsigned long angleHighStart = 0;
bool stableClimbDetected = false;
static float prevPitch = 0;
static bool pitchRising = true;


// Behavior params - tune these for your robot & ramp
const float ANGLE_ASCEND = 15.0;   // when pitch rises above this, we assume climbing
const float ANGLE_FLAT   = 1.0;   // when pitch falls below this after climb => top
const int   FORWARD_SPEED = 175;  // 0-255 PWM for climbing
const int   ROTATION_SPEED = 185; // PWM during in-place rotation

// Gyro integration params
float gyroZBias = 0.0;    // will be calibrated at startup
unsigned long lastMicros = 0;
float smoothedPitch = 0.0;
const float SMOOTH_ALPHA = 0.25;  // smoothing for pitch (EMA)

void setup() {
  Serial.begin(115200);
  Wire.begin();
  lcd.begin(16, 2);


  // motors
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  stopRobot();

  // MPU
  mpu.initialize();
  lcd.clear(); lcd.setCursor(0,0); lcd.print("MPU Calibrating");
  if (!mpu.testConnection()) {
    lcd.setCursor(0,1); lcd.print("MPU FAIL");
    while (1);
  }

  // calibrate gyro Z bias (average for ~1 second)
  const int CAL_SAMPLES = 400;
  long sum = 0;
  for (int i = 0; i < CAL_SAMPLES; ++i) {
    int16_t gx, gy, gz;
    mpu.getRotation(&gx, &gy, &gz); // raw gyro LSB
    sum += gz;
    delay(2); // small wait between reads
  }
  gyroZBias = (float)sum / CAL_SAMPLES;
  Serial.print("gyroZBias: "); Serial.println(gyroZBias);

  lcd.clear(); lcd.setCursor(0,0);
  lcd.print("Ready");
  delay(600);
  lastMicros = micros();
}

void loop() {
  // main behavior: drive forward, display pitch, detect "top", stop 4s, rotate 360
  forward();


  int16_t ax, ay, az;
  int16_t gx, gy, gz;
  mpu.getAcceleration(&ax, &ay, &az);
  mpu.getRotation(&gx, &gy, &gz); 
  float pitch = atan2((float)ax, sqrt((float)ay*(float)ay + (float)az*(float)az)) * 180.0 / PI;

  // smooth pitch (EMA)
  smoothedPitch = SMOOTH_ALPHA * pitch + (1.0 - SMOOTH_ALPHA) * smoothedPitch;

  // display
  lcd.setCursor(0,0);
  lcd.print("Pitch: ");
  lcd.print(smoothedPitch, 1);
  lcd.print((char)223); lcd.print("  "); // degree symbol

  // ---------------- Stable Climb Detection -----------------
  if (!stableClimbDetected) {
      if (smoothedPitch >= ANGLE_ASCEND) {
          if (angleHighStart == 0) {angleHighStart = millis();}
          if (millis() - angleHighStart >= 150) {
              stableClimbDetected = true;
              startedClimb = true;
              Serial.println("Stable climb detected");
          }
      } else {
          angleHighStart = 0;
      }
  }

  // ---------------- Max Pitch Update -----------------
const unsigned long STABLE_TIME_MS = 150; // ignore spikes < 100 ms
static unsigned long lastRiseTime = 0;
const float MIN_PITCH_RISE = 0.2; // degrees

  if (startedClimb && !reachedTop) {
    if (smoothedPitch - 10 > prevPitch){
      pitchRising = false;
    }
    if (smoothedPitch - prevPitch < MIN_PITCH_RISE && smoothedPitch > maxPitch && pitchRising==true) {
        maxPitch = smoothedPitch;
        lastRiseTime = millis(); // record last true rise
    } else {
        // If pitch hasn’t risen for STABLE_TIME_MS → freeze maxPitch
        if (millis() - lastRiseTime > STABLE_TIME_MS) {
              // pitch stopped rising → do nothing
        }
      }
  }
  prevPitch = smoothedPitch;


  // ---------------- Detect Top of Ramp -----------------
  if (startedClimb && !reachedTop && smoothedPitch <= ANGLE_FLAT) {
      reachedTop = true;

      stopRobot();
      lcd.setCursor(0,1);
      lcd.print("At top - wait 4s ");
      Serial.println("Reached top: stopping 4s");
      delay(4000);

      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Max angle:");
      lcd.setCursor(0,1);
      lcd.print(maxPitch,1);
      lcd.print((char)223);

      rotate360WithGyro();
      stopRobot();
      delay(10);
      moveDown();
      delay(1500);
      stopRobot();
      while(1);
  }
  // small loop delay / sample interval
  delay(10);
}


// ------------ Motor helpers ------------
void forward() {
  analogWrite(ENA, 200);
  analogWrite(ENB, 245);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void moveDown() {
  analogWrite(ENA, 150);
  analogWrite(ENB, 150);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopRobot() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

// ------------ Rotation using gyro integration ------------
void rotate360WithGyro() {
  // rotate in place: left forward, right backward
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, ROTATION_SPEED);
  analogWrite(ENB, ROTATION_SPEED);

  // integrate gyro z to get yaw (degrees)
  float accumulated = 0.0;
  unsigned long tPrev = micros();

  while (accumulated < 360.0) {
    int16_t gx, gy, gz;
    mpu.getRotation(&gx, &gy, &gz); 
    unsigned long tNow = micros();
    float dt = (tNow - tPrev) / 1000000.0; // seconds
    tPrev = tNow;

    // convert raw gz to deg/s. For default full scale ±250 dps: scale = 131 LSB/(deg/s)
    float gz_dps = ((float)gz - gyroZBias) / 131.0;
    accumulated += fabs(gz_dps) * dt; 

    // small safety: break if takes too long
    static unsigned long startTime = 0;
    if (startTime == 0) startTime = millis();
    if (millis() - startTime > 8000) { // 8 s safety limit
      Serial.println("Rotation timeout");
      break;
    }

    delay(5); // short wait to yield
  }

  // stop motors
  stopRobot();
  delay(200);
}
