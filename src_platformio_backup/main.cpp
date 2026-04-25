// Zeus Interface — ESP32-S3 StinkBoxController v1.3
#include <Arduino.h>
#include <lvgl.h>

#include "config.h"
#include "console.h"
#include "hardware/display.h"
#include "hardware/touch.h"
#include "hardware/hall.h"
#include "hardware/io.h"
#include "hardware/button_led.h"
#include "state/cycle.h"
#include "state/app_state.h"

namespace hw   = zeus::hw;
namespace appst= zeus::state;

// LVGL needs a 5ms tick source — we lean on LV_TICK_CUSTOM (lv_conf.h), which reads millis().

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[zeus] boot");

  lv_init();
  hw::display::begin();
  hw::touch::begin();

  hw::io::begin();
  hw::hall::begin();
  hw::button_led::begin();

  zeus::cycle::begin();
  appst::begin();
  zeus::console::begin();
}

void loop() {
  const uint32_t now = millis();

  // Hardware polls first (affect state machine immediately).
  hw::hall::tick();
  hw::io::tick();
  hw::button_led::tick();

  // Feed the button state into the hold-to-start tracker.
  appst::hold_tick(hw::io::button_pressed());

  // Cycle and app state.
  zeus::cycle::tick();
  appst::tick();

  // LVGL rendering tick.
  lv_timer_handler();

  zeus::console::poll();

  // Yield so we don't starve the FreeRTOS scheduler.
  (void)now;
  delay(5);
}
