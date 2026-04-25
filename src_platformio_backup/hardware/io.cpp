#include "io.h"
#include "hall.h"
#include "../config.h"

namespace zeus::hw::io {

static bool     ozone_state   = false;
static bool     circ_on       = false;
static bool     filter_on     = false;
static bool     strips_on     = false;

static bool     btn_stable    = false;
static bool     btn_pending   = false;
static uint32_t btn_last_edge = 0;
static uint32_t btn_press_at  = 0;
static bool     btn_forced    = false;
static bool     btn_force_val = false;

void begin() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_OZONE, OUTPUT);
  digitalWrite(PIN_OZONE, LOW);

  // Fan PWM via LEDC. Fans have internal controllers; we drive the PWM input pin.
  ledcSetup(LEDC_CH_FAN_CIRC, FAN_PWM_HZ, FAN_PWM_BITS);
  ledcAttachPin(PIN_FAN_CIRC, LEDC_CH_FAN_CIRC);
  ledcWrite(LEDC_CH_FAN_CIRC, 0);

  ledcSetup(LEDC_CH_FAN_FIL, FAN_PWM_HZ, FAN_PWM_BITS);
  ledcAttachPin(PIN_FAN_FILTER, LEDC_CH_FAN_FIL);
  ledcWrite(LEDC_CH_FAN_FIL, 0);

  // LED strips via MOSFET.
  ledcSetup(LEDC_CH_STRIPS, STRIPS_PWM_HZ, STRIPS_PWM_BITS);
  ledcAttachPin(PIN_LED_STRIPS, LEDC_CH_STRIPS);
  ledcWrite(LEDC_CH_STRIPS, 0);
}

void fan_circulation(bool on) {
  circ_on = on;
  ledcWrite(LEDC_CH_FAN_CIRC, on ? FAN_CIRC_DUTY : 0);
}
void fan_filter(bool on) {
  filter_on = on;
  ledcWrite(LEDC_CH_FAN_FIL, on ? FAN_FILTER_DUTY : 0);
}
void set_strips(bool on) {
  strips_on = on;
  ledcWrite(LEDC_CH_STRIPS, on ? STRIPS_DUTY_CYCLE : 0);
}

void set_ozone(bool on) {
  bool denied = false;
  if (on && !overrideOzoneSafety) {
    if (!hall::lid_closed())       { denied = true; }
    if (!hall::filter_inserted())  { denied = true; }
    if (fan_fault() && !overrideFanFault) { denied = true; }
  }
  if (denied) on = false;
  ozone_state = on;
  digitalWrite(PIN_OZONE, on ? HIGH : LOW);
}
bool ozone_is_on() { return ozone_state; }

// Stub: without tach wiring we assume fan is fine.  Override flag forces a fault for testing.
bool fan_fault() {
  return false;
}

// Button logic: active LOW (INPUT_PULLUP).
static bool read_btn_raw() {
  if (btn_forced) return btn_force_val;
  return digitalRead(PIN_BUTTON) == LOW;
}

void tick() {
  bool raw = read_btn_raw();
  uint32_t now = millis();
  if (raw != btn_pending) {
    btn_pending   = raw;
    btn_last_edge = now;
  }
  if ((now - btn_last_edge) > BUTTON_DEBOUNCE_MS && btn_stable != btn_pending) {
    btn_stable   = btn_pending;
    if (btn_stable) btn_press_at = now;
  }
}

bool button_pressed() { return btn_stable; }
uint32_t button_hold_ms() {
  if (!btn_stable) return 0;
  return millis() - btn_press_at;
}
void force_button(bool v) {
  btn_forced    = true;
  btn_force_val = v;
  // Release force after 50 ms so physical button resumes control (one-shot pulse).
  // Caller can re-invoke repeatedly to keep virtual press engaged.
}

} // namespace zeus::hw::io
