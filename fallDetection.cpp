#include "fallDetection.h"
#include <Arduino.h>
#include <Wire.h>

FALLDETECTION::FALLDETECTION()
    : _state(State::MONITORING), _faintStartTime(0) {}


void FALLDETECTION::initMPU() {
    Wire.begin();
    _mpu.initialize();

    if (!_mpu.testConnection()) {
        Serial.println("[FallDetection] MPU6050 connection FAILED");
        return;
    }

    _mpu.setFullScaleAccelRange(MPU6050_ACCEL_FS_8); 
    _mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_500);

    Serial.println("[FallDetection] MPU6050 ready");
}

float FALLDETECTION::getAccelMagnitude() {
    int16_t ax, ay, az, gx, gy, gz;
    _mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

    float fx = ax / 4096.0f;
    float fy = ay / 4096.0f;
    float fz = az / 4096.0f;
    return sqrt(fx*fx + fy*fy + fz*fz);
}

float FALLDETECTION::getGyroMagnitude() {
    int16_t ax, ay, az, gx, gy, gz;
    _mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

    float rx = gx / 65.5f;
    float ry = gy / 65.5f;
    float rz = gz / 65.5f;
    return sqrt(rx*rx + ry*ry + rz*rz);
}


bool FALLDETECTION::isPersonFainted() {
    float accel = getAccelMagnitude();
    float gyro  = getGyroMagnitude();

    switch (_state) {

        case State::MONITORING:
            if (accel > FALL_ACCEL_THRESHOLD) {
                Serial.printf("[FallDetection] Impact! accel=%.2f g\n", accel);
                _state = State::FALL_DETECTED;
            }
            break;

        case State::FALL_DETECTED:
            if (accel < FAINT_ACCEL_THRESHOLD && gyro < FAINT_GYRO_THRESHOLD) {
                _faintStartTime = millis();
                _state = State::CHECKING_FAINT;
                Serial.println("[FallDetection] Stillness detected — starting 10s timer");
            } else {
                _state = State::MONITORING;
            }
            break;

        case State::CHECKING_FAINT:
            if (accel > FAINT_ACCEL_THRESHOLD || gyro > FAINT_GYRO_THRESHOLD) {
                Serial.println("[FallDetection] Movement detected — resetting");
                _state = State::MONITORING;
            } else if (millis() - _faintStartTime >= FAINT_DURATION_MS) {
                Serial.println("[FallDetection] *** FAINT CONFIRMED after 10s ***");
                _state = State::MONITORING;  // reset for next cycle
                return true;
            }
            break;
    }

    return false;
}