
#define motor_in1 11
#define motor_in2 0
#define motor_in3 12
#define motor_in4 13

#define trigPin A4
#define echoPin A5

#define obstacleDistance 20

long duration;
float distance;

void setup() {

  Serial.begin(9600);

  pinMode(motor_in1, OUTPUT);
  pinMode(motor_in2, OUTPUT);
  pinMode(motor_in3, OUTPUT);
  pinMode(motor_in4, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

void loop() {

  // Measure distance
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    distance = 999;
  }
  else {
    distance = duration * 0.0343 / 2;
  }

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Obstacle detection
  if (distance <= obstacleDistance) {

    // Stop motors
    digitalWrite(motor_in1, LOW);
    digitalWrite(motor_in2, LOW);
    digitalWrite(motor_in3, LOW);
    digitalWrite(motor_in4, LOW);

    Serial.println("OBSTACLE DETECTED");

  }

  else {

    // Move forward
    digitalWrite(motor_in1, HIGH);
    digitalWrite(motor_in2, LOW);

    digitalWrite(motor_in3, HIGH);
    digitalWrite(motor_in4, LOW);
  }

  delay(50);
}
