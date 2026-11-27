#include "ServoDriver.h"

static constexpr uint8_t  SERVO_RES_BITS = 16;
static constexpr uint32_t SERVO_FREQ_HZ  = 50;   // periodo de 20 ms
static constexpr uint32_t SERVO_PERIOD_TICKS = 1UL << SERVO_RES_BITS;
static constexpr uint8_t SERVO_IDLE_LEVEL = SERVO_PWM_INVERTED ? HIGH : LOW;

void ServoDriver::begin(uint8_t pin, uint8_t channel) {
  pin_ = pin; ch_ = channel;
  digitalWrite(pin_, SERVO_IDLE_LEVEL);
  pinMode(pin_, OUTPUT);            // nivel inativo conforme a polaridade configurada
  ledcSetup(ch_, SERVO_FREQ_HZ, SERVO_RES_BITS);
}

void ServoDriver::write(float degrees) {
  if (degrees < 0) degrees = 0;
  if (degrees > 180) degrees = 180;
  float us = SERVO_US_MIN + (SERVO_US_MAX - SERVO_US_MIN) * (degrees / 180.0f);
  uint32_t duty = (uint32_t)(us / 20000.0f * ((1UL << SERVO_RES_BITS) - 1));
  // O periodo tem 2^bits ticks. Com NPN, o tempo LOW no GPIO corresponde
  // ao tempo HIGH no servo; complementar por 65536 preserva esse tempo.
  if (SERVO_PWM_INVERTED) duty = SERVO_PERIOD_TICKS - duty;
  if (!active_) {
    // Vincula o canal ao timer antes de aplicar o primeiro duty.
    ledcAttachPin(pin_, ch_);
    ledcWrite(ch_, duty);
    active_ = true;
    lastDuty_ = duty;
  }
  if (duty != lastDuty_) { ledcWrite(ch_, duty); lastDuty_ = duty; }
}

void ServoDriver::release() {
  if (!active_) return;
  // Prepara o nivel GPIO antes de desconectar o periferico PWM.
  digitalWrite(pin_, SERVO_IDLE_LEVEL);
  ledcDetachPin(pin_);
  pinMode(pin_, OUTPUT);
  digitalWrite(pin_, SERVO_IDLE_LEVEL);
  active_ = false;
}
