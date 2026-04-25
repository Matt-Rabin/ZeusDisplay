#include "button_led.h"
#include "../config.h"
#include <Arduino.h>
#include <math.h>

namespace zeus::hw::button_led {

static Mode     g_mode = Mode::Off;
static uint32_t g_anchor_ms = 0;      // so mode changes begin at phase 0

void begin() {
  ledcSetup(LEDC_CH_BTN_LED, LED_PWM_HZ, LED_PWM_BITS);
  ledcAttachPin(PIN_BTN_LED, LEDC_CH_BTN_LED);
  ledcWrite(LEDC_CH_BTN_LED, 0);
}

void set_mode(Mode m) {
  if (m == g_mode) return;
  g_mode      = m;
  g_anchor_ms = millis();
  if (m == Mode::Off)    ledcWrite(LEDC_CH_BTN_LED, 0);
  if (m == Mode::Steady) ledcWrite(LEDC_CH_BTN_LED, LED_STEADY_DUTY);
}

Mode current() { return g_mode; }

void tick() {
  if (g_mode != Mode::PulseSin) return;
  // Smooth sin²: 0 → 1 → 0 across a full period. Uses (1 - cos)/2.
  const float t = (float)((millis() - g_anchor_ms) % LED_PULSE_PERIOD_MS)
                / (float)LED_PULSE_PERIOD_MS;
  const float k = 0.5f - 0.5f * cosf(2.0f * PI * t);
  const uint8_t duty = (uint8_t)(LED_PULSE_MIN_DUTY
                                + (LED_PULSE_MAX_DUTY - LED_PULSE_MIN_DUTY) * k);
  ledcWrite(LEDC_CH_BTN_LED, duty);
}

} // namespace zeus::hw::button_led
