#pragma once
#include <Arduino.h>

#if defined(BOARD_ESP32_S3) || defined(CONFIG_IDF_TARGET_ESP32S3)
// Hindari GPIO 19-20 (USB native) dan GPIO 35-37 (Octal PSRAM pada N16R8).
constexpr uint8_t PIN_IMU_SDA = 8;
constexpr uint8_t PIN_IMU_SCL = 9;

constexpr uint8_t PIN_MOTOR_PWMA = 4;
constexpr uint8_t PIN_MOTOR_AIN1 = 5;
constexpr uint8_t PIN_MOTOR_AIN2 = 6;
constexpr uint8_t PIN_MOTOR_STBY = 7;
constexpr uint8_t PIN_MOTOR_BIN1 = 15;
constexpr uint8_t PIN_MOTOR_BIN2 = 16;
constexpr uint8_t PIN_MOTOR_PWMB = 17;

constexpr uint8_t PIN_ENC_LEFT_A  = 10;
constexpr uint8_t PIN_ENC_LEFT_B  = 11;
constexpr uint8_t PIN_ENC_RIGHT_A = 12;
constexpr uint8_t PIN_ENC_RIGHT_B = 13;

#else
// Hindari GPIO 12 pada ESP32 klasik karena strapping tegangan flash saat boot.
constexpr uint8_t PIN_IMU_SDA = 21;
constexpr uint8_t PIN_IMU_SCL = 22;

constexpr uint8_t PIN_MOTOR_PWMA = 25;
constexpr uint8_t PIN_MOTOR_AIN1 = 26;
constexpr uint8_t PIN_MOTOR_AIN2 = 27;
constexpr uint8_t PIN_MOTOR_STBY = 14;
constexpr uint8_t PIN_MOTOR_BIN1 = 16;
constexpr uint8_t PIN_MOTOR_BIN2 = 17;
constexpr uint8_t PIN_MOTOR_PWMB = 13;

// Pin 18, 19, 32, 33 memiliki resistor pull-up internal (berbeda dengan 34-39).
constexpr uint8_t PIN_ENC_LEFT_A  = 32;
constexpr uint8_t PIN_ENC_LEFT_B  = 33;
constexpr uint8_t PIN_ENC_RIGHT_A = 18;
constexpr uint8_t PIN_ENC_RIGHT_B = 19;
#endif

constexpr uint8_t MPU_I2C_ADDR = 0x68;
constexpr uint32_t I2C_CLOCK_HZ = 400000;

// 20 kHz menempatkan bunyi switching PWM di luar rentang pendengaran manusia.
constexpr uint32_t MOTOR_PWM_FREQ_HZ = 20000;
constexpr uint8_t MOTOR_PWM_RES_BITS = 8;
constexpr int MOTOR_PWM_MAX = 255;

// Ganti nilai offset berikut dengan hasil pembacaan test_imu_offset pada unit aktual.
constexpr float IMU_ACCEL_X_OFFSET = 0.0f;
constexpr float IMU_ACCEL_Y_OFFSET = 0.0f;
constexpr float IMU_ACCEL_Z_OFFSET = 0.0f;
constexpr float IMU_GYRO_X_OFFSET  = 0.0f;
constexpr float IMU_GYRO_Y_OFFSET  = 0.0f;
constexpr float IMU_GYRO_Z_OFFSET  = 0.0f;

// Set TRUE jika sumbu kemiringan maju-mundur berada pada rotasi sumbu X, FALSE jika sumbu Y.
constexpr bool PITCH_USES_GYRO_Y = true;
constexpr bool INVERT_LEFT_MOTOR = false;
constexpr bool INVERT_RIGHT_MOTOR = false;

// Nilai awal sebelum tuning aktual pada rangka yang sudah terpasang baterai.
constexpr int DEFAULT_PWM_DEADZONE = 28;
constexpr float DEFAULT_BASE_SETPOINT_DEG = 0.0f;
constexpr float DEFAULT_KP = 18.0f;
constexpr float DEFAULT_KI = 0.8f;
constexpr float DEFAULT_KD = 0.65f;
constexpr float DEFAULT_VEL_KP = 0.015f;

// Batas keamanan agar roda otomatis berhenti saat robot sudah terjatuh.
constexpr float FALL_CUTOFF_DEG = 40.0f;
constexpr float RECOVER_ANGLE_DEG = 8.0f;

// Konfigurasi titik akses Wi-Fi lokal untuk pengendali jarak jauh lewat browser HP.
constexpr const char* WIFI_AP_SSID = "Kelompok13-SBR";
constexpr const char* WIFI_AP_PASS = "b401its26";
