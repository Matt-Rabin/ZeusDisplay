#pragma once
#include <Arduino.h>

namespace zeus::hw::hall {
  void begin();
  void tick();
  bool lid_closed();
  bool filter_inserted();
  bool raw_lid();
  bool raw_filter();
}
