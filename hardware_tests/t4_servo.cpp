// T4 - Servo: vai entre angleClosed e angleOpen (GateConfig) a cada 2 s, sem delay() no movimento.
// Use para CALIBRAR os angulos: altere os valores abaixo ate o palito ficar horizontal/vertical sem forcar.
// ATENCAO: servo com fonte externa de 5 V e GND comum com o ESP32.
#include <Arduino.h>
#include <hal/gpio_ll.h>
#include <soc/gpio_struct.h>
#include "ServoDriver.h"
static ServoDriver servo;
static const float ANG_A = GateConfig().angleClosed;
static const float ANG_B = GateConfig().angleOpen;
void setup() { Serial.begin(115200); servo.begin(PIN_SERVO); Serial.printf("Servo: %.0f <-> %.0f graus\n", ANG_A, ANG_B); }
void loop() {
  static uint32_t t0 = 0; static bool toB = false;
  if (millis() - t0 >= 2000 || t0 == 0) {
    t0 = millis(); toB = !toB;
    servo.write(toB ? ANG_B : ANG_A);
    // Habilita tambem a leitura do proprio pino, mantendo o PWM como saida.
    // Assim o teste mede o pulso eletrico no GPIO, alem do angulo solicitado.
    gpio_ll_input_enable(&GPIO, static_cast<gpio_num_t>(PIN_SERVO));
    const unsigned long pulseUs = pulseIn(PIN_SERVO, SERVO_PWM_INVERTED ? LOW : HIGH, 60000);
    Serial.printf("[%lu ms] servo -> %.0f graus | GPIO %u | PWM %lu Hz | duty %lu | rota %lu | pulso %lu us | invertido %u\n",
                  static_cast<unsigned long>(t0), toB ? ANG_B : ANG_A, PIN_SERVO,
                  static_cast<unsigned long>(ledcReadFreq(0)),
                  static_cast<unsigned long>(ledcRead(0)),
                  static_cast<unsigned long>(GPIO.func_out_sel_cfg[PIN_SERVO].func_sel), pulseUs,
                  static_cast<unsigned>(SERVO_PWM_INVERTED));
  }
}
