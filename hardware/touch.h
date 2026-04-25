#pragma once
#include "lv_conf_setup.h"
#include <lvgl.h>

namespace zeus::hw::touch {
  void begin();
  bool pressed();
  int16_t x();
  int16_t y();
}
