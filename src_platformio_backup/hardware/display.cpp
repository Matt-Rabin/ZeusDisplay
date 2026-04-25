#include "display.h"
#include "../config.h"
#include <TFT_eSPI.h>

namespace zeus::hw::display {

static TFT_eSPI tft;

// Draw buffer in PSRAM, 1/4 screen (320 * 60 * 2 = 38 400 B).
static constexpr uint32_t kBufLines = 60;
static lv_disp_draw_buf_t draw_buf;
static lv_color_t*        buf1 = nullptr;
static lv_color_t*        buf2 = nullptr;
static lv_disp_drv_t      disp_drv;

static void flush_cb(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* pixels) {
  const uint32_t w = (area->x2 - area->x1 + 1);
  const uint32_t h = (area->y2 - area->y1 + 1);
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  // LV_COLOR_16_SWAP=1 in lv_conf.h means LVGL already produces big-endian
  // RGB565 bytes, so tell TFT_eSPI NOT to swap again.
  tft.pushColors((uint16_t*)pixels, w * h, false);
  tft.endWrite();
  lv_disp_flush_ready(drv);
}

void set_backlight(uint8_t duty) {
  ledcWrite(LEDC_CH_BACKLIGHT, duty);
}

void begin() {
  // Backlight PWM so we can dim on idle.
  ledcSetup(LEDC_CH_BACKLIGHT, 5000, 8);
  ledcAttachPin(PIN_LCD_BL, LEDC_CH_BACKLIGHT);
  set_backlight(0);  // start dark; unblank after LVGL draws first frame

  tft.begin();
  tft.setRotation(1);          // 320x240 landscape, USB on the right
  tft.fillScreen(TFT_BLACK);

  buf1 = (lv_color_t*)heap_caps_malloc(TFT_HEIGHT * kBufLines * sizeof(lv_color_t),
                                       MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  buf2 = (lv_color_t*)heap_caps_malloc(TFT_HEIGHT * kBufLines * sizeof(lv_color_t),
                                       MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  // Fall back to any heap if internal DMA heap is short.
  if (!buf1) buf1 = (lv_color_t*)ps_malloc(TFT_HEIGHT * kBufLines * sizeof(lv_color_t));
  if (!buf2) buf2 = (lv_color_t*)ps_malloc(TFT_HEIGHT * kBufLines * sizeof(lv_color_t));

  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, TFT_HEIGHT * kBufLines);

  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res  = 320;
  disp_drv.ver_res  = 240;
  disp_drv.flush_cb = flush_cb;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  set_backlight(BACKLIGHT_DUTY);
}

} // namespace zeus::hw::display
