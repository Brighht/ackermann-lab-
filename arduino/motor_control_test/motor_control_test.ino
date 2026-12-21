#include <Wire.h>

#define DEVICE_I2C_ADDR 0x34
#define MOTOR_TYPE_ADDR 20
#define MOTOR_FIXED_SPEED_ADDR 51
#define MOTOR_ENCODER_POLARITY_ADDR 21

bool motorReady = false;
bool testCompleted = false;

int8_t car_forward[4] = {30, 0, -30, 0};
int8_t car_stop[4] = {0, 0, 0, 0};

uint8_t writeRegister(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(DEVICE_I2C_ADDR);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission();
}

uint8_t writeMotorSpeeds(int8_t *speeds) {
    Wire.beginTransmission(DEVICE_I2C_ADDR);
    Wire.write(MOTOR_FIXED_SPEED_ADDR);
    for (uint8_t i = 0; i < 4; i++) {
        Wire.write(speeds[i]);
    }
    return Wire.endTransmission();
}

void setup() {
    Wire.begin();
    Serial.begin(9600);
    Serial.println("System Initialized");
    delay(200);

    Wire.beginTransmission(DEVICE_I2C_ADDR);
    uint8_t status = Wire.endTransmission();

    if (status == 0) {
        Serial.println("Motor driver detected");
        uint8_t motorTypeStatus = writeRegister(MOTOR_TYPE_ADDR, 3);
        delay(5);
        uint8_t motorEncoderStatus = writeRegister(MOTOR_ENCODER_POLARITY_ADDR, 0);
        delay(2000);

        if (motorTypeStatus == 0 && motorEncoderStatus == 0) {
            motorReady = true;
            Serial.println("Motor configuration successful");
        } else {
            motorReady = false;
            Serial.println("Motor configuration failed");
        }
    } else {
        Serial.println("Motor driver not detected");
    }
}

void loop() {
    if (motorReady && !testCompleted) {
        uint8_t forwardStatus = writeMotorSpeeds(car_forward);
        if (forwardStatus == 0) {
            Serial.println("Forward command successful");
            delay(1000);
        } else {
            Serial.println("Forward command failed");
            motorReady = false;
        }

        uint8_t stopStatus = writeMotorSpeeds(car_stop);
        uint8_t retries = 0;
        while (stopStatus != 0 && retries < 3) {
            stopStatus = writeMotorSpeeds(car_stop);
            retries += 1;
        }

        if (stopStatus == 0) {
            Serial.println("Stop command successful");
        } else {
            motorReady = false;
            Serial.println("CRITICAL: Stop command failed");
        }
        testCompleted = true;
    }
}
