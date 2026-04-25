#pragma once
#include <stdint.h>

namespace zeus::hw::button_led {
  enum class Mode : uint8_t { Off, Steady, PulseSin };
  void begin();
  void set_mode(Mode m);
  Mode current();
  void tick();
}
