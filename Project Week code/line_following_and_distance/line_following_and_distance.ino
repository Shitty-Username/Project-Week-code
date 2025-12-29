#include <PinChangeInterrupt.h>
#include <LiquidCrystal.h>

// === IR Sensor Pins ===
#define IR_SENSOR_R A5   // Right IR
#define IR_SENSOR_L A4   // Left IR

// === Encoder Settings ===
#define LEFT_ENCODER 2
#define RIGHT_ENCODER 13
#define PULSES_PER_REV 20
#define WHEEL_DIAMETER 6.5  

volatile unsigned long leftCount = 0;
volatile unsigned long rightCount = 0;

unsigned long lastLeft = 0;
unsigned long lastRight = 0;

float leftDist = 0;
float rightDist = 0;
float Dist = 0;

bool movingForward = false;

unsigned long startTime = 0;
unsigned long stopTime = 0;
bool running = false;
bool halted = false;


// === Motor Pins ===
#define ENA 3
#define ENB 11
#define IN1 12
#define IN2 A3
#define IN3 A2
#define IN4 A1

// === LCD ===
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// === Setup ===
void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.print("Setting up");

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(IR_SENSOR_L, INPUT);
  pinMode(IR_SENSOR_R, INPUT);

  pinMode(LEFT_ENCODER, INPUT_PULLUP);
  pinMode(RIGHT_ENCODER, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(LEFT_ENCODER), leftPulse, RISING);
  attachPCINT(digitalPinToPCINT(RIGHT_ENCODER), rightPulse, RISING);

  Serial.println("Robot Ready!");
}

void loop() {
  if (halted) {
    stopRobot();
    return;
  }
  else{
    // === Update Distance Only When Moving Forward ===
    if (movingForward) {
      unsigned long newLeft  = leftCount - lastLeft;
      unsigned long newRight = rightCount - lastRight;

      float wheelCirc = 3.1416 * WHEEL_DIAMETER;

      leftDist  += (newLeft  / (float)PULSES_PER_REV) * wheelCirc;
      rightDist += (newRight / (float)PULSES_PER_REV) * wheelCirc;

      Dist = (leftDist + rightDist) / 2.0;

      lastLeft = leftCount;
      lastRight = rightCount;
    }

    lastLeft = leftCount;
    lastRight = rightCount;

    // === Display Distance ===
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Distance:");
    lcd.print(Dist, 1);
    lcd.print("cm");

    // === Read IR Sensors ===
    int leftVal  = analogRead(IR_SENSOR_L);
    int rightVal = analogRead(IR_SENSOR_R);

    float voltage_l = leftVal  * (5.0 / 1023.0);
    float voltage_r = rightVal * (5.0 / 1023.0);

    float V_th = 1.5;   // threshold

    Serial.print("L: ");
    Serial.print(voltage_l);
    Serial.print("  R: ");
    Serial.println(voltage_r);


    // === CASE 1: BOTH SENSORS ON BLACK (STOP) ===
    if (voltage_l <= V_th && voltage_r <= V_th) {

      halted = true;          // <- freeze robot forever
      stopRobot();

      if (running) {
        stopTime = millis();
        running = false;
      }

      float elapsedSec = (stopTime - startTime) / 1000.0;

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Dist:");
      lcd.print(Dist, 1);
      lcd.print("cm");

      lcd.setCursor(0, 1);
      lcd.print("Time:");
      lcd.print(elapsedSec, 2);
      lcd.print("s");

      while (halted){
        stopRobot();
      }
    }

    // === CASE 2: LEFT BLACK , RIGHT WHITE → TURN LEFT ===
    if (voltage_l <= V_th && voltage_r >= V_th) {
      stopRobot();
      delay(10);

      while (voltage_r >= V_th) {
        turnLeft();
        delay(10);
        rightVal = analogRead(IR_SENSOR_R);
        voltage_r = rightVal * (5.0 / 1023.0);
      }
      turnRight();
      delay(250);
      stopRobot();
      return;
    }

    // === CASE 3: LEFT WHITE, RIGHT BLACK → TURN RIGHT ===
    if (voltage_l >= V_th && voltage_r <= V_th) {
      stopRobot();
      delay(10);

      while (voltage_l >= V_th) {
        turnRight();
        delay(10);
        leftVal = analogRead(IR_SENSOR_L);
        voltage_l = leftVal * (5.0 / 1023.0);
      }
      turnLeft();
      delay(250);
      stopRobot();
      return;
    }

    // === CASE 4: BOTH WHITE → MOVE FORWARD ===
    if (voltage_l > V_th && voltage_r > V_th) {
      forward();
      return;
    }
  }
  
}

// === Interrupts ===
void leftPulse() { leftCount++; }
void rightPulse() { rightCount++; }

// === Movement Functions ===
void forward() {
  if (!running) {       // start timer once
    startTime = millis();
    running = true;
  }
  movingForward = true;
  analogWrite(ENA, 100);
  analogWrite(ENB, 100);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnLeft() {
  movingForward = false;
  analogWrite(ENA, 130);
  analogWrite(ENB, 170);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  movingForward = false;
  analogWrite(ENA, 170);
  analogWrite(ENB, 130);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopRobot() {
  movingForward = false;
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
