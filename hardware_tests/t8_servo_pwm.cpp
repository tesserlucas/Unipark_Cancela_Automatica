// T8 - PWM isolado no GPIO18, usando apenas o core Arduino-ESP32 2.x.
// Servo sem haste/carga: vermelho em 5 V externo, marrom/preto no GND
// comum da fonte e ESP32. Ligacao direta atual: laranja no GPIO18, sem inversao.
// Com NPN opcional: laranja no coletor, GPIO18 via 1 kohm na base, com inversao.
// Faz tres ciclos de 1500/1000/1500/2000 us e retorna ao centro.
// Depois desliga o sinal; EN/RESET repete o teste. Nao inicia Wi-Fi.
#include <Arduino.h>
#include "config.h" // somente para compartilhar a polaridade eletrica

static constexpr uint8_t PWM_PIN = 18;
static constexpr uint8_t PWM_CHANNEL = 0;
static constexpr uint8_t PWM_BITS = 16;
static constexpr uint32_t PWM_HZ = 50;
static constexpr uint32_t PERIOD_US = 1000000UL / PWM_HZ;
static constexpr uint32_t MAX_DUTY = (1UL << PWM_BITS) - 1;
static constexpr uint8_t IDLE_LEVEL = SERVO_PWM_INVERTED ? HIGH : LOW;
static constexpr uint16_t PULSES_US[] = {1500, 1000, 1500, 2000};
static bool ready = false;

static void writePulse(uint16_t pulseUs) {
  const uint32_t pulseTicks = static_cast<uint32_t>(pulseUs) * MAX_DUTY / PERIOD_US;
  const uint32_t duty = SERVO_PWM_INVERTED ? (1UL << PWM_BITS) - pulseTicks : pulseTicks;
  ledcWrite(PWM_CHANNEL, duty);
  Serial.printf("GPIO %u | pulso %u us | PWM %lu Hz | duty %lu\n",
                PWM_PIN, pulseUs,
                static_cast<unsigned long>(ledcReadFreq(PWM_CHANNEL)),
                static_cast<unsigned long>(ledcRead(PWM_CHANNEL)));
}

void setup() {
  Serial.begin(115200);
  digitalWrite(PWM_PIN, IDLE_LEVEL);
  pinMode(PWM_PIN, OUTPUT);
  if (ledcSetup(PWM_CHANNEL, PWM_HZ, PWM_BITS) <= 0) {
    Serial.println("ERRO: nao foi possivel iniciar o PWM");
    return;
  }
  // Mantem a saida inativa ate o primeiro pulso, inclusive com NPN.
  ledcWrite(PWM_CHANNEL, SERVO_PWM_INVERTED ? (1UL << PWM_BITS) : 0);
  ledcAttachPin(PWM_PIN, PWM_CHANNEL);
  ready = true;
  Serial.printf("PWM isolado: 3 ciclos, cada posicao dura 2 segundos | invertido %u\n",
                static_cast<unsigned>(SERVO_PWM_INVERTED));
}

void loop() {
  static uint8_t step = 0;
  if (!ready) { delay(1000); return; }
  if (step < 12) {
    writePulse(PULSES_US[step % 4]);
    step++;
    delay(2000);
  } else if (step == 12) {
    writePulse(1500);
    delay(2000);
    ledcWrite(PWM_CHANNEL, SERVO_PWM_INVERTED ? (1UL << PWM_BITS) : 0);
    digitalWrite(PWM_PIN, IDLE_LEVEL);
    ledcDetachPin(PWM_PIN);
    pinMode(PWM_PIN, OUTPUT);
    digitalWrite(PWM_PIN, IDLE_LEVEL);
    Serial.println("Fim: PWM desligado. Pressione EN/RESET para repetir.");
    step++;
  } else {
    delay(100);
  }
}
