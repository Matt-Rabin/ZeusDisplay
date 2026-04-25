// Display bring-up + LVGL flush callback (TFT_eSPI + ILI9341V, landscape 320x240).
#pragma once
#include <lvgl.h>

namespace zeus::hw::display {
  void begin();
  void set_backlight(uint8_t duty);   // 0..255 via LEDC PWM on PIN_LCD_BL
}
