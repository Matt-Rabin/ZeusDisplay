// FT6336G capacitive touch → LVGL indev_drv (I2C on GPIO39/40, INT on GPIO38).
#pragma once
#include <lvgl.h>

namespace zeus::hw::touch {
  void begin();
}
