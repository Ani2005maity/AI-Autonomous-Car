#include <ESP32Servo.h>

Servo myServo;

// Motor pins
int IN1 = 25;
int IN2 = 26;
int ENA = 27;

// Ultrasonic
int trigPin = 32;


int echoPin = 33;

// Buzzer
int buzzer = 4;

// Servo angles
int center = 90;
int leftTurn = 75;
int rightTurn = 105;

// Speed
int normalSpeed = 140;
int boostSpeed = 235;
int reverseSpeed = 255;

// States
enum State {
  FORWARD,
  BRAKE,
  REVERSE,
  TURN,
  CHECK,
  RETURN_LANE   // 🔥 NEW STATE
};

State currentState = FORWARD;

unsigned long stateStartTime = 0;

long duration;
int distance;
bool turnRight = true;   // lane change direction

// ---------- FUNCTIONS ----------

int getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 20000);
  return duration * 0.034 / 2;
}

void moveForward(int spd) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  ledcWrite(ENA, spd);
}

void moveBackward(int spd) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  ledcWrite(ENA, spd);
}

void brake() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
  ledcWrite(ENA, 0);
}

// Torque forward
void torqueForward(int targetSpeed) {
  moveForward(255);
  delay(100);

  for (int s = 200; s <= targetSpeed; s += 5) {
    moveForward(s);
    delay(100);
  }
}

// Strong reverse
void strongReverse(int targetSpeed) {
  moveBackward(255);
  delay(80);

  for (int s = 200; s >= targetSpeed; s -= 5) {
    moveBackward(s);
    delay(20);
  }
}

void setup() {
  myServo.attach(14);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzer, OUTPUT);

  ledcAttach(ENA, 1000, 8);

  myServo.write(center);
}

// ---------- LOOP ----------

void loop() {

  distance = getDistance();

  switch (currentState) {

    // 🚗 NORMAL DRIVE
    case FORWARD:
      moveForward(normalSpeed);
      myServo.write(center);

      if (distance < 35) {
        currentState = BRAKE;
        stateStartTime = millis();
      }
      break;

    // 🛑 BRAKE
    case BRAKE:
      brake();
      moveBackward(220);
      delay(120);
      brake();

      currentState = REVERSE;
      stateStartTime = millis();
      break;

    // 🔙 REVERSE
    case REVERSE:

      if (getDistance() < 15) {
        brake();
        return;
      }

      strongReverse(reverseSpeed);

      if (millis() - stateStartTime > 350) {
        brake();

        turnRight = !turnRight;

        if (turnRight) myServo.write(rightTurn);
        else myServo.write(leftTurn);

        currentState = TURN;
        stateStartTime = millis();
      }
      break;

    // 🔄 OVERTAKE
    case TURN:

      digitalWrite(buzzer, HIGH);

      moveForward(180);
      delay(80);

      torqueForward(boostSpeed);

      if (getDistance() < 30) {
        brake();
        return;
      }

      if (millis() - stateStartTime > 450) {
        currentState = CHECK;
        stateStartTime = millis();
      }
      break;

    // 👀 CHECK SIDE LANE
    case CHECK:

      myServo.write(center);
      brake();

      if (getDistance() > 40) {
        digitalWrite(buzzer, LOW);
        currentState = RETURN_LANE;   // 🔥 GO BACK
        stateStartTime = millis();
      } else {
        turnRight = !turnRight;

        if (turnRight) myServo.write(rightTurn);
        else myServo.write(leftTurn);

        currentState = TURN;
        stateStartTime = millis();
      }
      break;

    // 🔁 RETURN TO ORIGINAL LANE
    case RETURN_LANE:

      // steer opposite to previous turn
      if (turnRight) {
        myServo.write(leftTurn);
      } else {
        myServo.write(rightTurn);
      }

      moveForward(boostSpeed);

      if (millis() - stateStartTime > 400) {
        myServo.write(center);
        currentState = FORWARD;
      }
      break;
  }
}