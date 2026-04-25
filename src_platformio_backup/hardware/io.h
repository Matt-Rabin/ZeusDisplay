// Fans, ozone gate, LED strips, and the physical button.
#pragma once
#include <Arduino.h>

namespace zeus::hw::io {
  void begin();
  void tick();                  // button debounce / state

  // Actuators.
  void fan_circulation(bool on);
  void fan_filter(bool on);
  void set_strips(bool on);
  void set_ozone(bool on);      // SAFE chokepoint (checks lid/filter/fan unless overridden)
  bool ozone_is_on();

  // Sensors.
  bool fan_fault();             // placeholder until tach wired — returns false unless forced

  // Button.
  bool button_pressed();        // debounced instantaneous state
  uint32_t button_hold_ms();    // milliseconds since press started (0 when released)
  void force_button(bool v);    // for testing / on-screen "hold" emulation
}
