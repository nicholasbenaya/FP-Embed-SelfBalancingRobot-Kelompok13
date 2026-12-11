#include <Arduino.h>
#include "imu_filter.h"

ImuSensor imu;
uint32_t lastMicros = 0;
uint32_t lastPrintMs = 0;

void measureStationaryOffsets() {
    Serial.println("\nTaruh robot/sensor mendatar dan diam selama 3 detik...");
    delay(1500);

    constexpr int SAMPLES = 1000;
    int64_t sumAx = 0, sumAy = 0, sumAz = 0;
    int64_t sumGx = 0, sumGy = 0, sumGz = 0;
    int valid = 0;

    for (int i = 0; i < SAMPLES; ++i) {
        ImuRawSample s{};
        if (imu.readRaw(s)) {
            sumAx += s.ax;
            sumAy += s.ay;
            sumAz += s.az;
            sumGx += s.gx;
            sumGy += s.gy;
            sumGz += s.gz;
            ++valid;
        }
        delay(2);
    }

    if (valid == 0) {
        Serial.println("Gagal membaca sampel IMU. Periksa kabel SDA, SCL, 3V3, dan GND.");
        return;
    }

    float avgAx = static_cast<float>(sumAx) / valid;
    float avgAy = static_cast<float>(sumAy) / valid;
    // Pada posisi datar sempurna, sumbu Z mengalami gravitasi 1g (+16384 LSB pada skala +/-2g).
    float avgAz = (static_cast<float>(sumAz) / valid) - 16384.0f;
    float avgGx = static_cast<float>(sumGx) / valid;
    float avgGy = static_cast<float>(sumGy) / valid;
    float avgGz = static_cast<float>(sumGz) / valid;

    Serial.println("\nSalin nilai berikut ke src/config.h:");
    Serial.printf("constexpr float IMU_ACCEL_X_OFFSET = %.2ff;\n", avgAx);
    Serial.printf("constexpr float IMU_ACCEL_Y_OFFSET = %.2ff;\n", avgAy);
    Serial.printf("constexpr float IMU_ACCEL_Z_OFFSET = %.2ff;\n", avgAz);
    Serial.printf("constexpr float IMU_GYRO_X_OFFSET  = %.2ff;\n", avgGx);
    Serial.printf("constexpr float IMU_GYRO_Y_OFFSET  = %.2ff;\n", avgGy);
    Serial.printf("constexpr float IMU_GYRO_Z_OFFSET  = %.2ff;\n\n", avgGz);
    Serial.println("Memulai aliran data Serial Plotter (ketik 'c' di Serial Monitor untuk kalibrasi ulang)...");
    delay(1500);
}

void setup() {
    Serial.begin(115200);
    delay(800);

    Serial.printf("Inisialisasi IMU pada SDA=%u, SCL=%u...\n", PIN_IMU_SDA, PIN_IMU_SCL);
    if (!imu.begin()) {
        Serial.println("IMU tidak terdeteksi pada alamat I2C 0x68!");
        while (true) {
            delay(1000);
        }
    }

    Serial.printf("IMU terdeteksi (WHO_AM_I = 0x%02X).\n", imu.readWhoAmI());
    measureStationaryOffsets();
    imu.calibrateGyro(400);
    lastMicros = micros();
}

void loop() {
    if (Serial.available() > 0) {
        char cmd = static_cast<char>(Serial.read());
        if (cmd == 'c' || cmd == 'C') {
            measureStationaryOffsets();
            imu.calibrateGyro(400);
            lastMicros = micros();
        }
    }

    uint32_t nowUs = micros();
    if (nowUs - lastMicros >= 5000) {
        float dt = (nowUs - lastMicros) * 1e-6f;
        lastMicros = nowUs;
        imu.update(dt);
    }

    uint32_t nowMs = millis();
    if (nowMs - lastPrintMs >= 20) {
        lastPrintMs = nowMs;
        // Format kompatibel dengan Arduino Serial Plotter maupun VS Code Teleplot.
        Serial.printf(
            ">RawPitch:%.2f,ComplementaryPitch:%.2f,KalmanPitch:%.2f\n",
            imu.rawPitchDeg(),
            imu.complementaryPitchDeg(),
            imu.kalmanPitchDeg()
        );
    }
}
