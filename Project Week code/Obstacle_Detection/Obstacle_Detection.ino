// HC-SR04 pins
#define TRIG_PIN 13
#define ECHO_PIN 2

// Motor pins
#define ENA 3
#define ENB 11
#define IN1 12
#define IN2 A3
#define IN3 A2
#define IN4 A1

// Motor speed (0-255)
#define MOTOR_SPEED 150

void setup() {
  // Initialize serial monitor
  Serial.begin(9600);

  // Initialize motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Initialize ultrasonic sensor pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
}

void loop() {
  long distance = getDistance(); // Measure distance in cm
  Serial.println(distance);

  if (distance > 0 && distance < 20) { // Obstacle detected within 20 cm
    stopRobot();
    delay(100);
    backward();
    delay(500);  // Reverse for 0.5 seconds
    turnRight();
    delay(400);  // Turn for 0.4 seconds (adjust for 90°)
  } else {
    forward();
  }

  delay(100);
}

// Function to measure distance using HC-SR04
long getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // Timeout 30 ms
  long distance = duration * 0.034 / 2; // Convert to cm
  return distance;
}

// Motor control functions
void forward() {
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void backward() {
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopRobot() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}
