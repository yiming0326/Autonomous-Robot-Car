#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <LiquidCrystal.h>
#include <math.h>

Adafruit_MPU6050 mpu;
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// MOTOR PINS
#define motor_in1 11
#define motor_in2 0
#define motor_in3 12
#define motor_in4 13

// ANGLE SETTINGS
float rampDifference = 20.0;
float flatDifference = 3.0;

// ANGLE VARIABLES
float startAngle = 0;
float currentAngle = 0;
float difference = 0;
float maxRampAngle = 0;

// GYROSCOPE CALIBRATION
float gyroZOffset = 0;

// ROBOT STATES
bool rampDetected = false;
bool robotStopped = false;
bool spinCompleted = false;


void setup() {

    lcd.begin(16, 2);

    // MOTOR SETUP
    pinMode(motor_in1, OUTPUT);
    pinMode(motor_in2, OUTPUT);
    pinMode(motor_in3, OUTPUT);
    pinMode(motor_in4, OUTPUT);

    stopMotors();

    // MPU6050 SETUP
    if (!mpu.begin()) {

        lcd.setCursor(0, 0);
        lcd.print("MPU NOT FOUND!");

        while (1) {
            stopMotors();
        }
    }

    mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
    mpu.setGyroRange(MPU6050_RANGE_250_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

    lcd.print("MPU6050 READY");
    delay(1000);


    // CALIBRATE GYROSCOPE
    lcd.clear();
    lcd.print("Calibrating...");

    float totalGyro = 0;

    for (int i = 0; i < 500; i++) {

        sensors_event_t a, g, temp;
        mpu.getEvent(&a, &g, &temp);

        totalGyro += g.gyro.z;

        delay(2);
    }

    gyroZOffset = totalGyro / 500.0;


    // RECORD STARTING ANGLE
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    startAngle = atan2(a.acceleration.x,
        sqrt(a.acceleration.y * a.acceleration.y +
             a.acceleration.z * a.acceleration.z))
             * 180.0 / PI;

    lcd.clear();
    lcd.print("STARTING...");
    delay(1000);

    // START MOVING
    moveForward();
}


void loop() {

    // READ MPU6050
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    // CALCULATE PITCH ANGLE
    currentAngle = atan2(a.acceleration.x,
        sqrt(a.acceleration.y * a.acceleration.y +
             a.acceleration.z * a.acceleration.z))
             * 180.0 / PI;

    // ANGLE DIFFERENCE FROM STARTING ANGLE
    difference = abs(currentAngle - startAngle);


    // DETECT RAMP
    if (!robotStopped) {

        if (difference >= rampDifference) {
            rampDetected = true;
        }

        // RECORD MAXIMUM RAMP ANGLE
        if (rampDetected && difference > maxRampAngle) {
            maxRampAngle = difference;
        }
    }


    // LCD DISPLAY
    if (!robotStopped) {

        lcd.setCursor(0, 0);
        lcd.print("Angle:");
        lcd.print(currentAngle, 1);
        lcd.print("      ");

        lcd.setCursor(0, 1);
        lcd.print("Diff:");
        lcd.print(difference, 1);
        lcd.print(" ");

        if (rampDetected) {
            lcd.print("RAMP");
        }
        else 
            lcd.print("FLAT");
        }

        lcd.print("   ");
    }


    // MOTOR CONTROL
    if (!robotStopped) {

        // DETECT RETURN TO FLAT
        if (rampDetected && difference <= flatDifference) {
            stopMotors();
            robotStopped = true;
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Max Ramp Angle:");
            lcd.setCursor(0, 1);
            lcd.print(maxRampAngle, 1);
            lcd.print((char)223);
            delay(4000);

            // PERFORM 360 DEGREE RIGHT SPIN
            if (!spinCompleted) {
                spinRight360();
                spinCompleted = true;
            }
            // FINAL STOP
            stopMotors();
            
            // DISPLAY MAXIMUM RAMP ANGLE
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Max Ramp Angle:");
            lcd.setCursor(0, 1);
            lcd.print(maxRampAngle, 1);
            lcd.print((char)223);

            // KEEP DISPLAY ON
            while (1) {
                stopMotors();
            }
        }
        else {
            moveForward();
        }
    }

    else {

        stopMotors();
    }

    delay(50);
}


// MOVE FORWARD AT FULL SPEED
void moveForward() {

    digitalWrite(motor_in1, HIGH);
    digitalWrite(motor_in2, LOW);

    digitalWrite(motor_in3, HIGH);
    digitalWrite(motor_in4, LOW);
}


// SPIN RIGHT 360 DEGREES
void spinRight360() {

    float totalRotation = 0;

    unsigned long previousTime = micros();

    lcd.clear();
    lcd.print("SPIN RIGHT");

    // LEFT MOTOR FORWARD
    digitalWrite(motor_in1, HIGH);
    digitalWrite(motor_in2, LOW);

    // RIGHT MOTOR BACKWARD
    digitalWrite(motor_in3, LOW);
    digitalWrite(motor_in4, HIGH);


    while (totalRotation < 2.0 * PI) {

        sensors_event_t a, g, temp;
        mpu.getEvent(&a, &g, &temp);

        unsigned long currentTime = micros();

        float dt = (currentTime - previousTime) / 1000000.0;

        previousTime = currentTime;

        // GYROSCOPE Z-AXIS
        float gyroZ = g.gyro.z - gyroZOffset;

        // ACCUMULATE ROTATION
        if (abs(gyroZ) > 0.03) {
            totalRotation += abs(gyroZ) * dt;
        }

        // DISPLAY SPIN ANGLE
        lcd.setCursor(0, 1);
        lcd.print("Angle:");
        lcd.print(totalRotation * 180.0 / PI, 0);
        lcd.print(" deg   ");
    }

    stopMotors();
}


// STOP MOTORS
void stopMotors() {

    digitalWrite(motor_in1, LOW);
    digitalWrite(motor_in2, LOW);

    digitalWrite(motor_in3, LOW);
    digitalWrite(motor_in4, LOW);
}
