#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "config.h"

struct ImuRawSample {
    int16_t ax;
    int16_t ay;
    int16_t az;
    int16_t gx;
    int16_t gy;
    int16_t gz;
};

class Kalman1D {
public:
    void reset(float initialAngleDeg) {
        angle_ = initialAngleDeg;
        bias_ = 0.0f;
        P_[0][0] = 0.0f;
        P_[0][1] = 0.0f;
        P_[1][0] = 0.0f;
        P_[1][1] = 0.0f;
    }

    float update(float accelAngleDeg, float gyroRateDegPerSec, float dt) {
        float rate = gyroRateDegPerSec - bias_;
        angle_ += dt * rate;

        P_[0][0] += dt * (dt * P_[1][1] - P_[0][1] - P_[1][0] + qAngle_);
        P_[0][1] -= dt * P_[1][1];
        P_[1][0] -= dt * P_[1][1];
        P_[1][1] += qBias_ * dt;

        float S = P_[0][0] + rMeasure_;
        float K0 = P_[0][0] / S;
        float K1 = P_[1][0] / S;

        float innovation = accelAngleDeg - angle_;
        angle_ += K0 * innovation;
        bias_ += K1 * innovation;

        float p00 = P_[0][0];
        float p01 = P_[0][1];
        P_[0][0] -= K0 * p00;
        P_[0][1] -= K0 * p01;
        P_[1][0] -= K1 * p00;
        P_[1][1] -= K1 * p01;

        unbiasedRate_ = gyroRateDegPerSec - bias_;
        return angle_;
    }

    float angle() const { return angle_; }
    float unbiasedRate() const { return unbiasedRate_; }

private:
    float qAngle_ = 0.001f;
    float qBias_ = 0.003f;
    float rMeasure_ = 0.03f;
    float angle_ = 0.0f;
    float bias_ = 0.0f;
    float unbiasedRate_ = 0.0f;
    float P_[2][2] = {{0.0f, 0.0f}, {0.0f, 0.0f}};
};

class ImuSensor {
public:
    bool begin() {
        Wire.begin(PIN_IMU_SDA, PIN_IMU_SCL, I2C_CLOCK_HZ);
        Wire.setTimeOut(5);

        // Bangunkan sensor dan kunci referensi clock ke PLL gyro X agar lebih stabil dari osilator RC.
        if (!writeReg(0x6B, 0x01)) {
            return false;
        }
        delay(20);

        // DLPF_CFG = 3 (~44 Hz) meredam getaran mekanis frekuensi tinggi dari gearbox motor sebelum masuk I2C.
        writeReg(0x1A, 0x03);
        writeReg(0x19, 0x04);
        writeReg(0x1B, 0x08); // +/- 500 deg/s (65.5 LSB/deg/s)
        writeReg(0x1C, 0x00); // +/- 2g (16384 LSB/g)

        // Khusus MPU6500/MPU9250, filter akselerometer berada di register terpisah 0x1D (ACCEL_CONFIG_2).
        uint8_t id = readWhoAmI();
        if (id == 0x70 || id == 0x71) {
            writeReg(0x1D, 0x03);
        }

        ImuRawSample s{};
        if (!readRaw(s)) {
            return false;
        }
        float initPitch = computeAccelPitchDeg(s);
        compAngle_ = initPitch;
        kalman_.reset(initPitch);
        return true;
    }

    uint8_t readWhoAmI() {
        Wire.beginTransmission(MPU_I2C_ADDR);
        Wire.write(0x75);
        if (Wire.endTransmission(false) != 0) {
            return 0xFF;
        }
        if (Wire.requestFrom(MPU_I2C_ADDR, static_cast<uint8_t>(1)) != 1) {
            return 0xFF;
        }
        return Wire.read();
    }

    void calibrateGyro(uint16_t samples = 400) {
        double sumGx = 0.0, sumGy = 0.0, sumGz = 0.0;
        uint16_t valid = 0;
        for (uint16_t i = 0; i < samples; ++i) {
            ImuRawSample s{};
            if (readRaw(s)) {
                sumGx += s.gx;
                sumGy += s.gy;
                sumGz += s.gz;
                ++valid;
            }
            delay(2);
        }
        if (valid > 0) {
            runtimeGyroOffsetX_ = static_cast<float>(sumGx / valid);
            runtimeGyroOffsetY_ = static_cast<float>(sumGy / valid);
            runtimeGyroOffsetZ_ = static_cast<float>(sumGz / valid);
        }

        ImuRawSample s{};
        if (readRaw(s)) {
            float initPitch = computeAccelPitchDeg(s);
            compAngle_ = initPitch;
            kalman_.reset(initPitch);
        }
    }

    bool readRaw(ImuRawSample& out) {
        Wire.beginTransmission(MPU_I2C_ADDR);
        Wire.write(0x3B);
        if (Wire.endTransmission(false) != 0) {
            return false;
        }
        if (Wire.requestFrom(MPU_I2C_ADDR, static_cast<uint8_t>(14)) != 14) {
            return false;
        }
        out.ax = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
        out.ay = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
        out.az = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
        Wire.read(); // Lewati 2 byte sensor suhu internal
        Wire.read();
        out.gx = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
        out.gy = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
        out.gz = static_cast<int16_t>((Wire.read() << 8) | Wire.read());
        return true;
    }

    bool update(float dt) {
        ImuRawSample s{};
        if (!readRaw(s)) {
            return false;
        }

        rawPitchDeg_ = computeAccelPitchDeg(s);
        float gyroX = (static_cast<float>(s.gx) - runtimeGyroOffsetX_) / 65.5f;
        float gyroY = (static_cast<float>(s.gy) - runtimeGyroOffsetY_) / 65.5f;
        gyroRateDegPerSec_ = PITCH_USES_GYRO_Y ? gyroY : gyroX;

        constexpr float COMP_ALPHA = 0.98f;
        compAngle_ = COMP_ALPHA * (compAngle_ + gyroRateDegPerSec_ * dt) + (1.0f - COMP_ALPHA) * rawPitchDeg_;
        kalmanAngle_ = kalman_.update(rawPitchDeg_, gyroRateDegPerSec_, dt);
        return true;
    }

    float rawPitchDeg() const { return rawPitchDeg_; }
    float complementaryPitchDeg() const { return compAngle_; }
    float kalmanPitchDeg() const { return kalmanAngle_; }
    float unbiasedGyroRate() const { return kalman_.unbiasedRate(); }

private:
    bool writeReg(uint8_t reg, uint8_t val) {
        Wire.beginTransmission(MPU_I2C_ADDR);
        Wire.write(reg);
        Wire.write(val);
        return Wire.endTransmission(true) == 0;
    }

    float computeAccelPitchDeg(const ImuRawSample& s) const {
        float ax = static_cast<float>(s.ax) - IMU_ACCEL_X_OFFSET;
        float ay = static_cast<float>(s.ay) - IMU_ACCEL_Y_OFFSET;
        float az = static_cast<float>(s.az) - IMU_ACCEL_Z_OFFSET;

        if (PITCH_USES_GYRO_Y) {
            return atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;
        }
        return atan2f(ay, sqrtf(ax * ax + az * az)) * RAD_TO_DEG;
    }

    Kalman1D kalman_;
    float runtimeGyroOffsetX_ = IMU_GYRO_X_OFFSET;
    float runtimeGyroOffsetY_ = IMU_GYRO_Y_OFFSET;
    float runtimeGyroOffsetZ_ = IMU_GYRO_Z_OFFSET;
    float rawPitchDeg_ = 0.0f;
    float gyroRateDegPerSec_ = 0.0f;
    float compAngle_ = 0.0f;
    float kalmanAngle_ = 0.0f;
};
