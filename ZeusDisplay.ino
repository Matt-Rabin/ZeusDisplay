// Zeus Interface — ESP32-S3 StinkBoxController v1.3
// Requires ESP32 Arduino core >= 3.0.0 (C++17) and LVGL 8.3.x
#if __cplusplus < 201703L
  #error "C++17 required. In Arduino IDE: install 'esp32 by Espressif' board package >= 3.0.0"
#endif

#include "lv_conf_setup.h"
#include <lvgl.h>
#include "config.h"
#include "console.h"
#include "ui/screens.h"
#include "hardware/display.h"
#include "hardware/touch.h"
#include "hardware/hall.h"
#include "hardware/io.h"
#include "hardware/button_led.h"
#include "state/cycle.h"
#include "state/app_state.h"
#include "net/wifi_provision.h"
#include "net/twilio.h"

namespace hw    = zeus::hw;
namespace appst = zeus::state;
namespace ui    = zeus::ui;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[zeus] boot");

  load_persisted_settings();
  ui::init_clock_from_persisted();
  lv_init();
  hw::display::begin();
  hw::touch::begin();

  hw::io::begin();
  hw::hall::begin();
  hw::button_led::begin();

  zeus::cycle::begin();
  zeus::net::begin();
  zeus::net::twilio::begin();
  appst::begin();
  zeus::console::begin();
}

void loop() {
  hw::hall::tick();
  hw::io::tick();
  hw::button_led::tick();

  appst::hold_tick(hw::io::button_pressed());

  zeus::cycle::tick();
  appst::tick();
  zeus::net::tick();
  zeus::net::twilio::tick();

  lv_timer_handler();

  zeus::console::poll();

  delay(5);
}
