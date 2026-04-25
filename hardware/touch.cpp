#include "touch.h"
#include "config.h"
#include <Wire.h>

namespace zeus::hw::touch {

static constexpr uint8_t FT6336_ADDR = 0x38;
static lv_indev_drv_t indev_drv;
static int16_t last_x = 0;
static int16_t last_y = 0;
static bool    last_pressed = false;

static bool read_regs(uint8_t reg, uint8_t* out, size_t n) {
  Wire.beginTransmission(FT6336_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  size_t got = Wire.requestFrom((uint16_t)FT6336_ADDR, (uint16_t)n, true);
  if (got != n) return false;
  for (size_t i = 0; i < n; ++i) out[i] = Wire.read();
  return true;
}

static void read_cb(lv_indev_drv_t*, lv_indev_data_t* data) {
  uint8_t buf[7];
  if (!read_regs(0x00, buf, 7)) {
    data->state   = LV_INDEV_STATE_REL;
    data->point.x = last_x; data->point.y = last_y;
    last_pressed  = false;
    return;
  }
  uint8_t n_touches = buf[2] & 0x0F;
  if (n_touches > 0 && n_touches < 3) {
    uint16_t raw_x = ((buf[3] & 0x0F) << 8) | buf[4];
    uint16_t raw_y = ((buf[5] & 0x0F) << 8) | buf[6];
    // Rotation=1 (landscape): portrait (raw_x, raw_y) → landscape (raw_y, 240-raw_x)
    int16_t x = 319 - (int16_t)raw_y;
    int16_t y = (int16_t)raw_x;
    if (x < 0) x = 0; if (x > 319) x = 319;
    if (y < 0) y = 0; if (y > 239) y = 239;
    last_x = x; last_y = y; last_pressed = true;
    data->state   = LV_INDEV_STATE_PR;
    data->point.x = x;
    data->point.y = y;
  } else {
    data->state   = LV_INDEV_STATE_REL;
    data->point.x = last_x; data->point.y = last_y;
    last_pressed  = false;
  }
}

void begin() {
  Wire.begin(PIN_CTP_SDA, PIN_CTP_SCL, 400000);
  pinMode(PIN_CTP_INT, INPUT_PULLUP);
  Wire.beginTransmission(FT6336_ADDR);
  Wire.write(0xA4); Wire.write(0x00);
  Wire.endTransmission();

  lv_indev_drv_init(&indev_drv);
  indev_drv.type    = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = read_cb;
  lv_indev_drv_register(&indev_drv);
}

bool pressed() {
  return last_pressed;
}

int16_t x() {
  return last_x;
}

int16_t y() {
  return last_y;
}

} // namespace zeus::hw::touch
