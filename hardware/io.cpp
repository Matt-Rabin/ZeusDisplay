#include "io.h"
#include "hall.h"
#include "config.h"

namespace zeus::hw::io {

static bool     ozone_state = false;
static bool     btn_stable = false, btn_pending = false;
static uint32_t btn_last_edge = 0, btn_press_at = 0;
static bool     btn_forced = false, btn_force_val = false;

void begin() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_OZONE, OUTPUT);
  digitalWrite(PIN_OZONE, LOW);

  ledcAttachChannel(PIN_FAN_CIRC, FAN_PWM_HZ, FAN_PWM_BITS, LEDC_CH_FAN_CIRC);
  ledcWriteChannel(LEDC_CH_FAN_CIRC, 0);

  ledcAttachChannel(PIN_FAN_FILTER, FAN_PWM_HZ, FAN_PWM_BITS, LEDC_CH_FAN_FIL);
  ledcWriteChannel(LEDC_CH_FAN_FIL, 0);

  ledcAttachChannel(PIN_LED_STRIPS, STRIPS_PWM_HZ, STRIPS_PWM_BITS, LEDC_CH_STRIPS);
  ledcWriteChannel(LEDC_CH_STRIPS, 0);
}

void fan_circulation(bool on) { ledcWriteChannel(LEDC_CH_FAN_CIRC, on ? FAN_CIRC_DUTY    : 0); }
void fan_filter(bool on)      { ledcWriteChannel(LEDC_CH_FAN_FIL,  on ? FAN_FILTER_DUTY  : 0); }
void set_strips(bool on)      { ledcWriteChannel(LEDC_CH_STRIPS,   on ? STRIPS_DUTY_CYCLE : 0); }

void set_ozone(bool on) {
  if (on && !overrideOzoneSafety) {
    if (!hall::lid_closed())                    on = false;
    if (!hall::filter_inserted())               on = false;
    if (fan_fault() && !overrideFanFault)       on = false;
  }
  ozone_state = on;
  digitalWrite(PIN_OZONE, on ? HIGH : LOW);
}
bool ozone_is_on() { return ozone_state; }
bool fan_fault()   { return false; }  // tach not wired; always healthy

static bool read_btn_raw() {
  if (btn_forced) return btn_force_val;
  return digitalRead(PIN_BUTTON) == LOW;
}

void tick() {
  bool raw = read_btn_raw();
  uint32_t now = millis();
  if (raw != btn_pending) { btn_pending = raw; btn_last_edge = now; }
  if ((now - btn_last_edge) > BUTTON_DEBOUNCE_MS && btn_stable != btn_pending) {
    btn_stable = btn_pending;
    if (btn_stable) btn_press_at = now;
  }
}

bool button_pressed()    { return btn_stable; }
uint32_t button_hold_ms(){ return btn_stable ? (millis() - btn_press_at) : 0; }
void force_button(bool v){
  btn_forced = v;
  btn_force_val = v;
}

} // namespace zeus::hw::io
