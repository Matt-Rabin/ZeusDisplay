#pragma once
#include <Arduino.h>

namespace zeus::hw::io {
  void begin();
  void tick();
  void fan_circulation(bool on);
  void fan_filter(bool on);
  void set_strips(bool on);
  void set_ozone(bool on);
  bool ozone_is_on();
  bool fan_fault();
  bool button_pressed();
  uint32_t button_hold_ms();
  void force_button(bool v);
}
