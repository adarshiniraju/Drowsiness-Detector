#include <ESP8266WiFi.h>

#define IN1  5   // D1
#define IN2  4   // D2
#define IN3  14  // D5
#define IN4  12  // D6

void driveCar() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  Serial.println("MOTORS: GO");
}

void stopCar() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  Serial.println("MOTORS: STOP");
}

void setup() {
  Serial.begin(9600);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  Serial.println("READY");
  driveCar();
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'S') {
      stopCar();
    } else if (cmd == 'G') {
      driveCar();
    }
  }
}