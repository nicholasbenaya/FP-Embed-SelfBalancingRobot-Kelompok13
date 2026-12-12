#pragma once
#include <Arduino.h>
#include "config.h"

namespace detail {
static volatile int32_t gEncLeftCount = 0;
static volatile int32_t gEncRightCount = 0;
static portMUX_TYPE gEncMux = portMUX_INITIALIZER_UNLOCKED;

static void IRAM_ATTR onLeftEncoderISR() {
    bool b = digitalRead(PIN_ENC_LEFT_B);
    portENTER_CRITICAL_ISR(&gEncMux);
    gEncLeftCount += (b ? -1 : 1);
    portEXIT_CRITICAL_ISR(&gEncMux);
}

static void IRAM_ATTR onRightEncoderISR() {
    bool b = digitalRead(PIN_ENC_RIGHT_B);
    portENTER_CRITICAL_ISR(&gEncMux);
    gEncRightCount += (b ? 1 : -1);
    portEXIT_CRITICAL_ISR(&gEncMux);
}
} // namespace detail

class MotorController {
public:
    void begin() {
        pinMode(PIN_MOTOR_AIN1, OUTPUT);
        pinMode(PIN_MOTOR_AIN2, OUTPUT);
        pinMode(PIN_MOTOR_BIN1, OUTPUT);
        pinMode(PIN_MOTOR_BIN2, OUTPUT);
        pinMode(PIN_MOTOR_STBY, OUTPUT);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcAttach(PIN_MOTOR_PWMA, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BITS);
        ledcAttach(PIN_MOTOR_PWMB, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BITS);
#else
        ledcSetup(0, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BITS);
        ledcSetup(1, MOTOR_PWM_FREQ_HZ, MOTOR_PWM_RES_BITS);
        ledcAttachPin(PIN_MOTOR_PWMA, 0);
        ledcAttachPin(PIN_MOTOR_PWMB, 1);
#endif

        pinMode(PIN_ENC_LEFT_A, INPUT_PULLUP);
        pinMode(PIN_ENC_LEFT_B, INPUT_PULLUP);
        pinMode(PIN_ENC_RIGHT_A, INPUT_PULLUP);
        pinMode(PIN_ENC_RIGHT_B, INPUT_PULLUP);

        attachInterrupt(digitalPinToInterrupt(PIN_ENC_LEFT_A), detail::onLeftEncoderISR, RISING);
        attachInterrupt(digitalPinToInterrupt(PIN_ENC_RIGHT_A), detail::onRightEncoderISR, RISING);

        stop();
    }

    void setDeadzone(int deadzone) {
        deadzone_ = constrain(deadzone, 0, 120);
    }

    int deadzone() const { return deadzone_; }

    void setMaxPwm(int maxPwm) {
        maxPwm_ = constrain(maxPwm, 60, MOTOR_PWM_MAX);
    }

    int maxPwm() const { return maxPwm_; }

    void drive(int leftCmd, int rightCmd, bool applyDeadzone = true) {
        digitalWrite(PIN_MOTOR_STBY, HIGH);

        int outL = INVERT_LEFT_MOTOR ? -leftCmd : leftCmd;
        int outR = INVERT_RIGHT_MOTOR ? -rightCmd : rightCmd;

        int appliedL = setChannel(PIN_MOTOR_AIN1, PIN_MOTOR_AIN2, PIN_MOTOR_PWMA, 0, outL, applyDeadzone);
        int appliedR = setChannel(PIN_MOTOR_BIN1, PIN_MOTOR_BIN2, PIN_MOTOR_PWMB, 1, outR, applyDeadzone);
        // Kembalikan ke tanda gerak logis (+ maju, - mundur) agar telemetri & grafik PWM tidak saling meniadakan.
        lastLeftPwm_ = INVERT_LEFT_MOTOR ? -appliedL : appliedL;
        lastRightPwm_ = INVERT_RIGHT_MOTOR ? -appliedR : appliedR;
    }

    void stop() {
        digitalWrite(PIN_MOTOR_AIN1, LOW);
        digitalWrite(PIN_MOTOR_AIN2, LOW);
        digitalWrite(PIN_MOTOR_BIN1, LOW);
        digitalWrite(PIN_MOTOR_BIN2, LOW);
        writePwm(PIN_MOTOR_PWMA, 0, 0);
        writePwm(PIN_MOTOR_PWMB, 1, 0);
        digitalWrite(PIN_MOTOR_STBY, LOW);
        lastLeftPwm_ = 0;
        lastRightPwm_ = 0;
    }

    void readEncoders(int32_t& leftCount, int32_t& rightCount) const {
        portENTER_CRITICAL(&detail::gEncMux);
        leftCount = detail::gEncLeftCount;
        rightCount = detail::gEncRightCount;
        portEXIT_CRITICAL(&detail::gEncMux);
    }

    void resetEncoders() {
        portENTER_CRITICAL(&detail::gEncMux);
        detail::gEncLeftCount = 0;
        detail::gEncRightCount = 0;
        portEXIT_CRITICAL(&detail::gEncMux);
    }

    int lastLeftPwm() const { return lastLeftPwm_; }
    int lastRightPwm() const { return lastRightPwm_; }

private:
    void writePwm(uint8_t pin, uint8_t channel, uint32_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        (void)channel;
        ledcWrite(pin, duty);
#else
        (void)pin;
        ledcWrite(channel, duty);
#endif
    }

    int setChannel(uint8_t in1, uint8_t in2, uint8_t pwmPin, uint8_t channel, int cmd, bool applyDeadzone) {
        if (cmd == 0) {
            digitalWrite(in1, LOW);
            digitalWrite(in2, LOW);
            writePwm(pwmPin, channel, 0);
            return 0;
        }

        bool forward = (cmd > 0);
        int mag = abs(cmd);
        int effDz = min(deadzone_, maxPwm_);
        if (applyDeadzone && effDz > 0) {
            // Kompensasi friksi statis gearbox tetap dibatasi agar tidak melewati maxPwm_.
            mag = effDz + ((mag * (maxPwm_ - effDz)) / maxPwm_);
        }
        mag = constrain(mag, 0, maxPwm_);

        digitalWrite(in1, forward ? HIGH : LOW);
        digitalWrite(in2, forward ? LOW : HIGH);
        writePwm(pwmPin, channel, static_cast<uint32_t>(mag));
        return forward ? mag : -mag;
    }

    int deadzone_ = DEFAULT_PWM_DEADZONE;
    int maxPwm_ = MOTOR_PWM_MAX;
    int lastLeftPwm_ = 0;
    int lastRightPwm_ = 0;
};
