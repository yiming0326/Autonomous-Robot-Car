#include <LiquidCrystal.h>

#define motor_in1 11
#define motor_in2 0
#define motor_in3 12
#define motor_in4 13

#define ir_left A3
#define ir_right A2
#define ir_centre A1

#define encoder_left 2
#define encoder_right 3

// Encoder counters
volatile long leftCount = 0;
volatile long rightCount = 0;

// Wheel specifications
const float wheelDiameter = 6.5;
const float pulsesPerRotation = 67.2;

// Distance checkpoint
const float targetDistance = 70.0;

bool checkpointReached = false;
bool checkpointWaiting = false;

unsigned long checkpointStartTime = 0;

// Timer
unsigned long movementTime = 0;
unsigned long startTime = 0;

bool moving = false;
bool runComplete = false;

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// Function declarations
void stopMotors();
void stop();

// Encoder interrupt functions
void countLeft() {
    leftCount++;
}

void countRight() {
    rightCount++;
}

void setup() {

    lcd.begin(16, 2);

    pinMode(motor_in1, OUTPUT);
    pinMode(motor_in2, OUTPUT);
    pinMode(motor_in3, OUTPUT);
    pinMode(motor_in4, OUTPUT);

    pinMode(ir_left, INPUT);
    pinMode(ir_right, INPUT);
    pinMode(ir_centre, INPUT);

    pinMode(encoder_left, INPUT_PULLUP);
    pinMode(encoder_right, INPUT_PULLUP);

    attachInterrupt(digitalPinToInterrupt(encoder_left), countLeft, RISING);
    attachInterrupt(digitalPinToInterrupt(encoder_right), countRight, RISING);

    lcd.clear();
}

void loop() {

    int L = digitalRead(ir_left);
    int R = digitalRead(ir_right);
    int C = digitalRead(ir_centre);

    // 1. TIMER START
    if (!runComplete && !moving) {
        startTime = millis();
        moving = true;
    }

    // 2. READ ENCODER COUNTS SAFELY
    long leftPulses;
    long rightPulses;

    noInterrupts();
    leftPulses = leftCount;
    rightPulses = rightCount;
    interrupts();

    // 3. DISTANCE CALCULATION
    float leftDistance =
        leftPulses * PI * wheelDiameter / pulsesPerRotation;

    float rightDistance =
        rightPulses * PI * wheelDiameter / pulsesPerRotation;

    float totalDistance =
        (leftDistance + rightDistance) / 2.0;

    // 4. 70 CM CHECKPOINT
    if (!checkpointReached && totalDistance >= targetDistance) {

        stopMotors();

        checkpointReached = true;
        checkpointWaiting = true;

        checkpointStartTime = millis();
    }

    // 5. WAIT FOR 2 SECONDS
    if (checkpointWaiting) {

        stopMotors();

        if (millis() - checkpointStartTime >= 2000) {

            checkpointWaiting = false;
        }
    }

    // 6. TIME CALCULATION
    unsigned long totalTime = movementTime;

    if (moving && !runComplete) {
        totalTime += millis() - startTime;
    }

    // 7. LCD DISPLAY
    lcd.setCursor(0, 1);

    lcd.print("D:");
    lcd.print(totalDistance, 1);
    lcd.print(" T:");
    lcd.print(totalTime / 1000);
    lcd.print("s   ");

    lcd.setCursor(0, 0);

    if (runComplete) {

        lcd.print("ROBOT STOPPED   ");

    }
    else if (checkpointWaiting) {

        lcd.print("WAITING 2 SEC   ");

    }
    else {

        lcd.print("L:");
        lcd.print(L);
        lcd.print(" C:");
        lcd.print(C);
        lcd.print(" R:");
        lcd.print(R);
        lcd.print("   ");
    }

    // 8. MOTOR CONTROL
    if (!runComplete && !checkpointWaiting) {

        // Straight
        if (L == 1 && C == 1 && R == 1) {
            digitalWrite(motor_in1, HIGH);
            digitalWrite(motor_in2, LOW);
            digitalWrite(motor_in3, HIGH);
            digitalWrite(motor_in4, LOW);
            delay(5);
        }
        // Left curve
        else if (L == 0 && C == 0 && R == 1) {
            digitalWrite(motor_in1, LOW);
            digitalWrite(motor_in2, LOW);
            digitalWrite(motor_in3, HIGH);
            digitalWrite(motor_in4, LOW);
            delay(1);
        }
        // Right curve
        else if (L == 1 && C == 0 && R == 0) {
            digitalWrite(motor_in1, HIGH);
            digitalWrite(motor_in2, LOW);
            digitalWrite(motor_in3, LOW);
            digitalWrite(motor_in4, LOW);
            delay(1);
        }
        // Sharp left
        else if (L == 0 && C == 1 && R == 1) {
            stopMotors();
            delay(100);
            digitalWrite(motor_in1, LOW);
            digitalWrite(motor_in2, HIGH);
            digitalWrite(motor_in3, HIGH);
            digitalWrite(motor_in4, LOW);
            delay(200);
        }
        // Sharp right
        else if (L == 1 && C == 1 && R == 0) {
            stopMotors();
            delay(100);
            digitalWrite(motor_in1, HIGH);
            digitalWrite(motor_in2, LOW);
            digitalWrite(motor_in3, LOW);
            digitalWrite(motor_in4, HIGH);
            delay(200);
        }
        // STOP
        else if (L == 0 && C == 1 && R == 0) {
            stop();
        }
    }
}

// STOP MOTORS
void stopMotors() {

    digitalWrite(motor_in1, LOW);
    digitalWrite(motor_in2, LOW);
    digitalWrite(motor_in3, LOW);
    digitalWrite(motor_in4, LOW);
}

// STOP ROBOT AND TIMER
void stop() {
    
    stopMotors();

    if (moving) {
        movementTime += millis() - startTime;
        moving = false;
    }

    runComplete = true;


}