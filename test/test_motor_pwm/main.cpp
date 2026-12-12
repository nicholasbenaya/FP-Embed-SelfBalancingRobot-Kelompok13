#include <Arduino.h>
#include "imu_filter.h"
#include "motor_control.h"

ImuSensor imu;
MotorController motors;
bool imuOk = false;
int manualPwm = 120;
uint32_t lastPrintMs = 0;

void checkImuStatus() {
    imuOk = imu.begin();
    if (imuOk) {
        ImuRawSample s{};
        bool readOk = imu.readRaw(s);
        imu.update(0.01f);
        Serial.printf("\n[IMU] MENYALA & TERDETEKSI (WHO_AM_I = 0x%02X, SDA=GPIO%d, SCL=GPIO%d)\n",
                      imu.readWhoAmI(), PIN_IMU_SDA, PIN_IMU_SCL);
        if (readOk) {
            Serial.printf("[IMU] Bacaan awal: Accel(%d, %d, %d) | Gyro(%d, %d, %d) | RawPitch=%.1f deg\n",
                          s.ax, s.ay, s.az, s.gx, s.gy, s.gz, imu.rawPitchDeg());
        }
    } else {
        Serial.printf("\n[IMU] TIDAK TERDETEKSI di I2C 0x68 (SDA=GPIO%d, SCL=GPIO%d)! Cek kabel 3V3/GND/SDA/SCL.\n",
                      PIN_IMU_SDA, PIN_IMU_SCL);
        Serial.println("[IMU] Pengetesan motor tetap bisa dilanjutkan.");
    }
}

void printHelp() {
    Serial.println("\n=== Menu Uji Cepat IMU & Motor JGA25-370 (L298N / TB6612FNG) ===");
    Serial.println("  t : Tes OTOMATIS (Kiri 1.5s -> Kanan 1.5s -> Maju 1.5s -> Mundur 1.5s -> Stop)");
    Serial.println("  l : Putar motor KIRI saja");
    Serial.println("  r : Putar motor KANAN saja");
    Serial.println("  f : Putar KEDUA motor MAJU");
    Serial.println("  b : Putar KEDUA motor MUNDUR");
    Serial.println("  + : Naikkan PWM (+20)");
    Serial.println("  - : Turunkan PWM (-20)");
    Serial.println("  d : Auto-sweep pencari nilai PWM_DEADZONE (berbasis encoder/visual)");
    Serial.println("  i : Cek ulang status IMU (menyala/tidak)");
    Serial.println("  s : STOP semua motor\n");
}

void runAutoSequence() {
    Serial.printf("\n[AUTO] Mulai tes gerak motor pada PWM = %d (pastikan roda bebas di udara)...\n", manualPwm);
    motors.stop();
    delay(400);

    Serial.println("[AUTO] 1/4 Motor KIRI maju (1.5 detik)...");
    motors.drive(manualPwm, 0, false);
    delay(1500);
    motors.stop();
    delay(600);

    Serial.println("[AUTO] 2/4 Motor KANAN maju (1.5 detik)...");
    motors.drive(0, manualPwm, false);
    delay(1500);
    motors.stop();
    delay(600);

    Serial.println("[AUTO] 3/4 KEDUA motor MAJU (1.5 detik)...");
    motors.drive(manualPwm, manualPwm, false);
    delay(1500);
    motors.stop();
    delay(600);

    Serial.println("[AUTO] 4/4 KEDUA motor MUNDUR (1.5 detik)...");
    motors.drive(-manualPwm, -manualPwm, false);
    delay(1500);
    motors.stop();
    Serial.println("[AUTO] Selesai. Semua motor berhenti.\n");
}

void runDeadzoneSweep() {
    Serial.println("\nMemulai sweep PWM 20..160 (amati pada PWM berapa roda mulai berputar)...");
    motors.stop();
    delay(500);

    int detectedLeft = -1;
    int detectedRight = -1;

    for (int pwm = 20; pwm <= 160; pwm += 5) {
        motors.resetEncoders();
        motors.drive(pwm, pwm, false);
        delay(350);

        int32_t encL = 0, encR = 0;
        motors.readEncoders(encL, encR);
        Serial.printf("Uji PWM = %3d | Delta Encoder Kiri = %4ld | Kanan = %4ld\n", pwm, encL, encR);

        if (detectedLeft < 0 && abs(encL) >= 4) detectedLeft = pwm;
        if (detectedRight < 0 && abs(encR) >= 4) detectedRight = pwm;
        if (detectedLeft > 0 && detectedRight > 0) break;
    }

    motors.stop();
    if (detectedLeft > 0 || detectedRight > 0) {
        int recommended = max(detectedLeft, detectedRight);
        Serial.printf("\nRekomendasi DEFAULT_PWM_DEADZONE = %d (L:%d, R:%d)\n\n",
                      recommended, detectedLeft, detectedRight);
    } else {
        Serial.println("\nEncoder tidak terpasang/belum terbaca. Catat visual PWM saat roda mulai bergerak.\n");
    }
}

void setup() {
    Serial.begin(115200);
    delay(800);
    motors.begin();
    checkImuStatus();
    printHelp();
}

void loop() {
    if (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        switch (c) {
            case 't':
            case 'T':
                runAutoSequence();
                break;
            case 'f':
            case 'F':
                Serial.printf("Maju kedua roda (PWM = %d)\n", manualPwm);
                motors.drive(manualPwm, manualPwm, false);
                break;
            case 'b':
            case 'B':
                Serial.printf("Mundur kedua roda (PWM = -%d)\n", manualPwm);
                motors.drive(-manualPwm, -manualPwm, false);
                break;
            case 'l':
            case 'L':
                Serial.printf("Motor KIRI saja (PWM = %d)\n", manualPwm);
                motors.drive(manualPwm, 0, false);
                break;
            case 'r':
            case 'R':
                Serial.printf("Motor KANAN saja (PWM = %d)\n", manualPwm);
                motors.drive(0, manualPwm, false);
                break;
            case '+':
                manualPwm = constrain(manualPwm + 20, 20, 255);
                Serial.printf("PWM uji disetel ke %d\n", manualPwm);
                break;
            case '-':
                manualPwm = constrain(manualPwm - 20, 20, 255);
                Serial.printf("PWM uji disetel ke %d\n", manualPwm);
                break;
            case 'd':
            case 'D':
                runDeadzoneSweep();
                break;
            case 'i':
            case 'I':
                checkImuStatus();
                break;
            case 's':
            case 'S':
                motors.stop();
                motors.resetEncoders();
                Serial.println("Motor STOP.");
                break;
            case 'h':
            case '?':
                printHelp();
                break;
            default:
                break;
        }
    }

    uint32_t now = millis();
    if (now - lastPrintMs >= 500) {
        lastPrintMs = now;
        int32_t encL = 0, encR = 0;
        motors.readEncoders(encL, encR);

        if (imuOk) {
            if (imu.update(0.5f)) {
                Serial.printf("IMU:OK(Pitch=%5.1f deg) | PWM[L:%4d R:%4d] | Enc[L:%5ld R:%5ld]\n",
                              imu.rawPitchDeg(), motors.lastLeftPwm(), motors.lastRightPwm(), encL, encR);
            } else {
                Serial.printf("IMU:READ_ERR            | PWM[L:%4d R:%4d] | Enc[L:%5ld R:%5ld]\n",
                              motors.lastLeftPwm(), motors.lastRightPwm(), encL, encR);
            }
        } else {
            Serial.printf("IMU:OFF                 | PWM[L:%4d R:%4d] | Enc[L:%5ld R:%5ld]\n",
                          motors.lastLeftPwm(), motors.lastRightPwm(), encL, encR);
        }
    }
}
