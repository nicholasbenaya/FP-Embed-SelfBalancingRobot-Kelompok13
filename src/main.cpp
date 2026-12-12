#include <Arduino.h>
#include "config.h"
#include "imu_filter.h"
#include "motor_control.h"
#include "web_remote.h"

ImuSensor imu;
MotorController motors;
WebRemoteServer remoteUi;

SharedRobotState gState;
portMUX_TYPE gStateMux = portMUX_INITIALIZER_UNLOCKED;

constexpr uint32_t CONTROL_PERIOD_MS = 5;   // Loop kendali deterministik 200 Hz
constexpr uint32_t DRIVE_TIMEOUT_MS  = 600; // Hentikan komando jalan jika sinyal Wi-Fi putus >600 ms
constexpr float MAX_TURN_PWM         = 38.0f;

void balanceControlTask(void* /*param*/) {
    TickType_t lastWake = xTaskGetTickCount();
    uint32_t prevUs = micros();
    uint32_t uprightSinceMs = 0;

    float integralError = 0.0f;
    float smoothedCruisePwm = 0.0f;
    float filteredWheelVel = 0.0f;
    float filteredPwm = 0.0f;
    int32_t prevAvgEnc = 0;
    bool isFallen = false;

    for (;;) {
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(CONTROL_PERIOD_MS));

        uint32_t nowUs = micros();
        float dt = (nowUs - prevUs) * 1e-6f;
        prevUs = nowUs;
        if (dt <= 0.0005f || dt > 0.05f) {
            dt = CONTROL_PERIOD_MS * 0.001f;
        }

        if (!imu.update(dt)) {
            motors.stop();
            continue;
        }

        int32_t encL = 0, encR = 0;
        motors.readEncoders(encL, encR);

        float kp, ki, kd, velKp, baseSp, cmdFwd, cmdTurn;
        int deadzone, maxPwm, drivePwm;
        bool armed, resetReq;
        uint32_t lastDriveMs;

        portENTER_CRITICAL(&gStateMux);
        kp = gState.kp;
        ki = gState.ki;
        kd = gState.kd;
        velKp = gState.velKp;
        baseSp = gState.baseSetpointDeg;
        deadzone = gState.pwmDeadzone;
        maxPwm = gState.maxPwm;
        drivePwm = gState.drivePwm;
        armed = gState.armed;
        cmdFwd = gState.cmdForward;
        cmdTurn = gState.cmdTurn;
        lastDriveMs = gState.lastDriveCmdMs;
        resetReq = gState.requestResetIntegrators;
        gState.requestResetIntegrators = false;
        portEXIT_CRITICAL(&gStateMux);

        motors.setDeadzone(deadzone);
        motors.setMaxPwm(maxPwm);

        if (resetReq) {
            integralError = 0.0f;
            motors.resetEncoders();
            encL = 0;
            encR = 0;
            prevAvgEnc = 0;
            filteredWheelVel = 0.0f;
            filteredPwm = 0.0f;
            smoothedCruisePwm = 0.0f;
        }

        uint32_t nowMs = millis();
        if (nowMs - lastDriveMs > DRIVE_TIMEOUT_MS) {
            cmdFwd = 0.0f;
            cmdTurn = 0.0f;
        }

        float pitch = imu.kalmanPitchDeg();
        float gyroRate = imu.unbiasedGyroRate();

        // Cutoff otomatis saat miring melampaui batas jatuh, dan pulih setelah ditegakkan stabil 300 ms.
        if (fabsf(pitch - baseSp) > FALL_CUTOFF_DEG) {
            isFallen = true;
            uprightSinceMs = 0;
        } else if (isFallen) {
            if (fabsf(pitch - baseSp) < RECOVER_ANGLE_DEG) {
                if (uprightSinceMs == 0) {
                    uprightSinceMs = nowMs;
                } else if (nowMs - uprightSinceMs >= 300) {
                    isFallen = false;
                    integralError = 0.0f;
                    motors.resetEncoders();
                    prevAvgEnc = 0;
                }
            } else {
                uprightSinceMs = 0;
            }
        }

        if (!armed || isFallen) {
            motors.stop();
            integralError = 0.0f;
            smoothedCruisePwm = 0.0f;
            filteredPwm = 0.0f;

            portENTER_CRITICAL(&gStateMux);
            gState.pitchDeg = pitch;
            gState.rawPitchDeg = imu.rawPitchDeg();
            gState.effectiveSetpointDeg = baseSp;
            gState.pwmLeft = 0;
            gState.pwmRight = 0;
            gState.encLeft = encL;
            gState.encRight = encR;
            gState.fallen = isFallen;
            portEXIT_CRITICAL(&gStateMux);
            continue;
        }

        int32_t avgEnc = (encL + encR) / 2;
        float rawWheelVel = static_cast<float>(avgEnc - prevAvgEnc) / dt;
        prevAvgEnc = avgEnc;
        filteredWheelVel = 0.85f * filteredWheelVel + 0.15f * rawWheelVel;

        // Cruise control loop tertutup: Maju/Mundur mengatur target kecepatan PWM secara halus (~250 ms),
        // sehingga saat berdiri diam rumusnya 100% identik dengan Rem Anti-Meluncur dan saat jalan tidak tersentak jatuh.
        float targetCruisePwm = cmdFwd * static_cast<float>(drivePwm);
        smoothedCruisePwm = 0.98f * smoothedCruisePwm + 0.02f * targetCruisePwm;

        float velTrimDeg = 0.0f;
        float effVelKp = (velKp > 0.002f) ? velKp : ((fabsf(smoothedCruisePwm) > 1.0f) ? 0.015f : 0.0f);
        if (effVelKp > 0.0f) {
            float velError = (encL == 0 && encR == 0)
                ? (filteredPwm - smoothedCruisePwm)
                : (filteredWheelVel - smoothedCruisePwm * 4.0f);
            velTrimDeg = constrain(-effVelKp * velError, -2.5f, 2.5f);
        }

        float effectiveSetpoint = baseSp + velTrimDeg;
        float error = pitch - effectiveSetpoint;

        integralError += error * dt;
        integralError = constrain(integralError, -120.0f, 120.0f);

        // Gunakan laju sudut langsung dari gyroscope bebas-bias untuk menghindari lonjakan turunan saat setpoint berubah.
        float pidOut = (kp * error) + (ki * integralError) + (kd * gyroRate);
        // Tanda positif sesuai arah belok kiri/kanan aktual pada robot Kelompok 13.
        float turnOffset = cmdTurn * MAX_TURN_PWM;

        int leftCmd  = constrain(static_cast<int>(lroundf(pidOut + turnOffset)), -maxPwm, maxPwm);
        int rightCmd = constrain(static_cast<int>(lroundf(pidOut - turnOffset)), -maxPwm, maxPwm);
        motors.drive(leftCmd, rightCmd, true);
        float avgAppliedPwm = 0.5f * static_cast<float>(motors.lastLeftPwm() + motors.lastRightPwm());
        filteredPwm = 0.96f * filteredPwm + 0.04f * avgAppliedPwm;

        portENTER_CRITICAL(&gStateMux);
        gState.pitchDeg = pitch;
        gState.rawPitchDeg = imu.rawPitchDeg();
        gState.effectiveSetpointDeg = effectiveSetpoint;
        gState.pwmLeft = motors.lastLeftPwm();
        gState.pwmRight = motors.lastRightPwm();
        gState.encLeft = encL;
        gState.encRight = encR;
        gState.fallen = false;
        portEXIT_CRITICAL(&gStateMux);
    }
}

void webServerTask(void* /*param*/) {
    for (;;) {
        remoteUi.handleClient();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void setup() {
    Serial.begin(115200);
    delay(400);

    motors.begin();
    if (!imu.begin()) {
        Serial.println("Gagal terhubung ke sensor IMU pada bus I2C!");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("Tahan robot tetap diam selama 1 detik untuk kalibrasi bias gyroscope...");
    imu.calibrateGyro(400);

    remoteUi.begin(&gState, &gStateMux);

    // Pisahkan loop kendali real-time di Core 1 agar trafik Wi-Fi pada Core 0 tidak menimbulkan jitter waktu.
    xTaskCreatePinnedToCore(balanceControlTask, "Balance200Hz", 6144, nullptr, 5, nullptr, 1);
    xTaskCreatePinnedToCore(webServerTask, "WebRemote", 6144, nullptr, 1, nullptr, 0);
}

void loop() {
    static uint32_t lastPlotMs = 0;
    uint32_t now = millis();
    if (now - lastPlotMs >= 40) {
        lastPlotMs = now;
        SharedRobotState snap{};
        portENTER_CRITICAL(&gStateMux);
        snap = gState;
        portEXIT_CRITICAL(&gStateMux);

        Serial.printf(
            ">RawPitch:%.2f,KalmanPitch:%.2f,Setpoint:%.2f,PWM_L:%d,PWM_R:%d\n",
            snap.rawPitchDeg,
            snap.pitchDeg,
            snap.effectiveSetpointDeg,
            snap.pwmLeft,
            snap.pwmRight
        );
    }
    vTaskDelay(pdMS_TO_TICKS(10));
}
