#include <Arduino.h>
#include "motor_control.h"

MotorController motors;
int manualPwm = 70;
uint32_t lastPrintMs = 0;

void printHelp() {
    Serial.println("\nMenu Uji Motor PWM & Encoder (TB6612FNG):");
    Serial.println("  f : Kedua roda maju");
    Serial.println("  b : Kedua roda mundur");
    Serial.println("  l : Uji roda kiri maju saja");
    Serial.println("  r : Uji roda kanan maju saja");
    Serial.println("  + : Naikkan PWM (+10)");
    Serial.println("  - : Turunkan PWM (-10)");
    Serial.println("  d : Auto-sweep pencari nilai PWM_DEADZONE");
    Serial.println("  s : Hentikan motor & reset encoder\n");
}

void runDeadzoneSweep() {
    Serial.println("\nMemulai pencarian PWM_DEADZONE (taruh roda menyentuh lantai atau tahan ringan)...");
    motors.stop();
    delay(600);

    int detectedLeft = -1;
    int detectedRight = -1;

    for (int pwm = 5; pwm <= 100; pwm += 3) {
        motors.resetEncoders();
        motors.drive(pwm, pwm, false);
        delay(350);

        int32_t encL = 0, encR = 0;
        motors.readEncoders(encL, encR);
        Serial.printf("Uji PWM Mentah = %3d | Delta Encoder Kiri = %4ld | Kanan = %4ld\n", pwm, encL, encR);

        if (detectedLeft < 0 && abs(encL) >= 4) {
            detectedLeft = pwm;
        }
        if (detectedRight < 0 && abs(encR) >= 4) {
            detectedRight = pwm;
        }
        if (detectedLeft > 0 && detectedRight > 0) {
            break;
        }
    }

    motors.stop();
    Serial.println("\nHasil deteksi deadzone:");
    if (detectedLeft > 0 || detectedRight > 0) {
        int recommended = max(detectedLeft, detectedRight);
        Serial.printf("  Deadzone Kiri  : PWM %d\n", detectedLeft);
        Serial.printf("  Deadzone Kanan : PWM %d\n", detectedRight);
        Serial.printf("  Rekomendasi DEFAULT_PWM_DEADZONE di src/config.h = %d\n\n", recommended);
    } else {
        Serial.println("  Pulsa encoder belum terbaca. Amati secara visual pada angka PWM berapa roda mulai berputar.\n");
    }
}

void setup() {
    Serial.begin(115200);
    delay(800);
    motors.begin();
    printHelp();
}

void loop() {
    if (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        switch (c) {
            case 'f':
                Serial.printf("Maju kedua roda (PWM mentah = %d)\n", manualPwm);
                motors.drive(manualPwm, manualPwm, false);
                break;
            case 'b':
                Serial.printf("Mundur kedua roda (PWM mentah = -%d)\n", manualPwm);
                motors.drive(-manualPwm, -manualPwm, false);
                break;
            case 'l':
                Serial.printf("Uji roda kiri saja (PWM mentah = %d)\n", manualPwm);
                motors.drive(manualPwm, 0, false);
                break;
            case 'r':
                Serial.printf("Uji roda kanan saja (PWM mentah = %d)\n", manualPwm);
                motors.drive(0, manualPwm, false);
                break;
            case '+':
                manualPwm = constrain(manualPwm + 10, 10, 255);
                Serial.printf("PWM uji disetel ke %d\n", manualPwm);
                break;
            case '-':
                manualPwm = constrain(manualPwm - 10, 10, 255);
                Serial.printf("PWM uji disetel ke %d\n", manualPwm);
                break;
            case 'd':
                runDeadzoneSweep();
                break;
            case 's':
                motors.stop();
                motors.resetEncoders();
                Serial.println("Motor dihentikan dan encoder di-reset.");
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
    if (now - lastPrintMs >= 250) {
        lastPrintMs = now;
        int32_t encL = 0, encR = 0;
        motors.readEncoders(encL, encR);
        Serial.printf("PWM[L:%4d R:%4d] | Encoder[L:%6ld R:%6ld]\n",
                      motors.lastLeftPwm(), motors.lastRightPwm(), encL, encR);
    }
}
