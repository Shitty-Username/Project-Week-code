#include <PinChangeInterrupt.h>
#include <LiquidCrystal.h>

#define LEFT_ENCODER 2
#define RIGHT_ENCODER 13
#define PULSES_PER_REV 20
#define WHEEL_DIAMETER 6.6
int pwmLeft = 80;
int pwmRight = 175;
volatile unsigned long leftCount = 0;
volatile unsigned long rightCount = 0;

unsigned long lastLeft = 0;
unsigned long lastRight = 0;

// === Define L298N control pins ===
#define ENA 3
#define ENB 11
#define IN1 12
#define IN2 A3
#define IN3 A2
#define IN4 A1

// === LCD Pins (RS, E, D4, D5, D6, D7) ===
LiquidCrystal lcd_1(8, 9, 4, 5, 6, 7);

unsigned long startMillis = 0;
unsigned long previousMillis = 0;
const unsigned long displayInterval = 1000;  // update every 1 second
const unsigned long runDuration = 10000;     // run for 10 seconds
int seconds = 0;
bool running = true;  // track if car should still move

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  lcd_1.begin(16, 2);
  lcd_1.print("Timer Start");
  delay(1000);
  lcd_1.clear();

  analogWrite(ENA, pwmLeft);
  analogWrite(ENB, pwmRight);
  Serial.begin(9600);

  pinMode(LEFT_ENCODER, INPUT_PULLUP);
  pinMode(RIGHT_ENCODER, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(LEFT_ENCODER), leftPulse, RISING);
  attachPCINT(digitalPinToPCINT(RIGHT_ENCODER), rightPulse, RISING);

  analogWrite(ENA, pwmLeft);
  analogWrite(ENB, pwmRight);

  startMillis = millis();  // record when the car starts
}

void loop() {
  unsigned long currentMillis = millis();

  if (running) {
    // Move forward during the 10-second period
    forward();

    // Update LCD every 1 second
    if (currentMillis - previousMillis >= displayInterval) {
      previousMillis = currentMillis;
      seconds = (currentMillis - startMillis) / 1000;

      lcd_1.clear();
      lcd_1.setCursor(0, 0);
      lcd_1.print("Running...");
      lcd_1.setCursor(0, 1);
      lcd_1.print("Time: ");
      lcd_1.print(seconds);
      lcd_1.print("s");
    }

    // Stop after 10 seconds
    if (currentMillis - startMillis >= runDuration) {
      stopRobot();
      running = false;
      lcd_1.clear();
      lcd_1.setCursor(0, 0);
      lcd_1.print("Stopped!");
      lcd_1.setCursor(0, 1);
      lcd_1.print("Total: ");
      lcd_1.print(seconds);
      lcd_1.print("s");
    }
  }
}

void forward() {
  analogWrite(ENA, 100);
  analogWrite(ENB, 100);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnRight() {
  analogWrite(ENA, 130);
  analogWrite(ENB, 170);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnLeft() {
  analogWrite(ENA, 170);
  analogWrite(ENB, 130);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopRobot() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}


void leftPulse() { leftCount++; }
void rightPulse() { rightCount++; }







  