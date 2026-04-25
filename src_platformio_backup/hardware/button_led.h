// Button LED control: OFF / STEADY / PULSE_SIN.
//   • PULSE_SIN — smooth sin² envelope while on the Mode-Select carousel.
//   • STEADY    — full duty while a cleaning cycle is running.
//   • OFF       — everywhere else.
#pragma once
#include <stdint.h>

namespace zeus::hw::button_led {
  enum class Mode : uint8_t { Off, Steady, PulseSin };
  void begin();
  void set_mode(Mode m);
  Mode current();
  void tick();   // call from main loop; handles sin-wave updates
}
