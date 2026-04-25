// Debounced hall-effect sensor reads. Hall1 = lid, Hall2 = filter.
#pragma once
#include <Arduino.h>

namespace zeus::hw::hall {
  void begin();
  void tick();             // call from main loop
  bool lid_closed();       // true when Hall1 magnet detected (or overridden)
  bool filter_inserted();  // true when Hall2 magnet detected (or overridden)
  // Raw (pre-override) readings for diagnostics.
  bool raw_lid();
  bool raw_filter();
}
