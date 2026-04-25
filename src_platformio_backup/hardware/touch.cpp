#include "touch.h"
#include "../config.h"
#include <Wire.h>

namespace zeus::hw::touch {

// FT6336G lives at 0x38.  Minimum register set we need:
//   0x02  number of touches
//   0x03  touch1_xh (upper 4 bits = x hi)
//   0x04  touch1_xl
//   0x05  touch1_yh (upper 4 bits = y hi)
//   0x06  touch1_yl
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
    data->state = last_pressed ? LV_INDEV_STATE_REL : LV_INDEV_STATE_REL;
    data->point.x = last_x; data->point.y = last_y;
    last_pressed = false;
    return;
  }
  uint8_t n_touches = buf[2] & 0x0F;
  if (n_touches > 0 && n_touches < 3) {
    uint16_t raw_x = ((buf[3] & 0x0F) << 8) | buf[4];
    uint16_t raw_y = ((buf[5] & 0x0F) << 8) | buf[6];
    // Display is rotated to landscape (rotation=1). Native touch origin is 240x320 portrait;
    // map portrait (raw_x, raw_y) → landscape (x, y): x = raw_y, y = 240 - raw_x.
    int16_t x = raw_y;
    int16_t y = 240 - (int16_t)raw_x;
    if (x < 0) x = 0; if (x > 319) x = 319;
    if (y < 0) y = 0; if (y > 239) y = 239;
    last_x = x; last_y = y;
    last_pressed = true;
    data->state   = LV_INDEV_STATE_PR;
    data->point.x = x;
    data->point.y = y;
  } else {
    data->state   = LV_INDEV_STATE_REL;
    data->point.x = last_x;
    data->point.y = last_y;
    last_pressed = false;
  }
}

void begin() {
  Wire.begin(PIN_CTP_SDA, PIN_CTP_SCL, 400000);
  pinMode(PIN_CTP_INT, INPUT_PULLUP);
  // Soft-init: set interrupt mode polling + gesture off. Ignore ack failure.
  Wire.beginTransmission(FT6336_ADDR);
  Wire.write(0xA4); Wire.write(0x00);   // G_MODE = polling
  Wire.endTransmission();

  lv_indev_drv_init(&indev_drv);
  indev_drv.type    = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = read_cb;
  lv_indev_drv_register(&indev_drv);
}

} // namespace zeus::hw::touch
