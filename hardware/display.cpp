#include <SPI.h>
#include <Adafruit_ILI9341.h>
#include "display.h"
#include "config.h"

namespace zeus::hw::display {

static SPIClass lcd_spi(HSPI);
static Adafruit_ILI9341 tft(&lcd_spi, PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_RST);

static constexpr uint32_t kScreenWidth = 320;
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
  // LV_COLOR_16_SWAP=1 means LVGL's RGB565 buffer is already byte-swapped for SPI output.
  tft.writePixels((uint16_t*)pixels, w * h, true, true);
  tft.endWrite();
  lv_disp_flush_ready(drv);
}

void set_backlight(uint8_t duty) {
  ledcWriteChannel(LEDC_CH_BACKLIGHT, duty);
}

void begin() {
  Serial.println("[zeus] display pwm");
  ledcAttachChannel(PIN_LCD_BL, 5000, 8, LEDC_CH_BACKLIGHT);
  set_backlight(0);

  Serial.println("[zeus] spi.begin");
  lcd_spi.begin(PIN_LCD_SCK, -1, PIN_LCD_MOSI, PIN_LCD_CS);

  Serial.println("[zeus] tft.begin");
  tft.begin();
  tft.setRotation(3);
  tft.invertDisplay(true);
  tft.fillScreen(ILI9341_BLACK);

  Serial.println("[zeus] display buffers");
  buf1 = (lv_color_t*)heap_caps_malloc(kScreenWidth * kBufLines * sizeof(lv_color_t),
                                       MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  buf2 = (lv_color_t*)heap_caps_malloc(kScreenWidth * kBufLines * sizeof(lv_color_t),
                                       MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  if (!buf1) buf1 = (lv_color_t*)ps_malloc(kScreenWidth * kBufLines * sizeof(lv_color_t));
  if (!buf2) buf2 = (lv_color_t*)ps_malloc(kScreenWidth * kBufLines * sizeof(lv_color_t));
  if (!buf1 || !buf2) {
    Serial.println("[zeus] display buffer alloc failed");
    return;
  }

  Serial.println("[zeus] lvgl display register");
  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, kScreenWidth * kBufLines);

  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res  = 320;
  disp_drv.ver_res  = 240;
  disp_drv.flush_cb = flush_cb;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  set_backlight(uiBrightnessDuty);
  Serial.println("[zeus] display ready");
}

} // namespace zeus::hw::display
