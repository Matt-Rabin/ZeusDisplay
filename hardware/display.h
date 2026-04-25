#pragma once
#include "lv_conf_setup.h"
#include <lvgl.h>

namespace zeus::hw::display {
  void begin();
  void set_backlight(uint8_t duty);
}
