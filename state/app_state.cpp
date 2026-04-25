#include "app_state.h"
#include "cycle.h"
#include "ui/screens.h"
#include "hardware/io.h"
#include "hardware/hall.h"
#include "hardware/touch.h"
#include "hardware/button_led.h"
#include "net/wifi_provision.h"
#include "config.h"
#include <Arduino.h>

namespace zeus::state {

namespace ui = zeus::ui;
namespace hw = zeus::hw;

static uint32_t boot_ms = 0, hold_started_ms = 0;
static bool     hold_active = false;
static float    hold_p = 0.0f;
static cycle::Phase last_cycle_phase = cycle::Phase::Idle;

static bool abort_confirm_allowed() {
  cycle::Status st = cycle::status();
  if (!st.active) return false;

  const uint32_t abort_enable_delay_s = (ABORT_ENABLE_DELAY_MS + 999UL) / 1000UL;
  if (st.total_elapsed_s < abort_enable_delay_s) return false;

  if (st.phase == cycle::Phase::Drying) return true;

  const uint32_t total_remaining = cycle::total_remaining_s();
  if (total_remaining <= (ABORT_DISABLE_FINAL_MINUTES * 60UL)) return false;

  return true;
}

void begin() { boot_ms = millis(); ui::show_boot(); }

void nav_boot()            { ui::show_boot(); }
void nav_menu()            { ui::show_menu(); }
void nav_mode_select()     { ui::show_mode_select(ui::selected_mode_index()); }
void nav_hold()            { ui::show_hold(); }
void nav_cycle()           { ui::show_cycle(); }
void nav_complete()        { ui::show_complete(); }
void nav_abort_request()   { if (abort_confirm_allowed()) ui::show_abort_confirm(); }
void nav_abort_execute()   {
  cycle::Status st = cycle::status();
  if (!st.active) return;
  if (st.phase == cycle::Phase::Drying) {
    cycle::cancel_immediate();
    ui::show_menu();
    return;
  }
  cycle::user_abort();
  ui::show_abort_countdown();
}
void nav_abort_confirm()   { ui::show_abort_confirm(); }
void nav_abort_countdown() { cycle::user_abort(); ui::show_abort_countdown(); }
void nav_error(uint8_t k)  { ui::show_error((ui::ErrorKind)k); }
void nav_info_hub()        { ui::show_info_hub(); }
void nav_onboarding(uint8_t s)     { ui::show_onboarding(s); }
void nav_tutorial_filter(uint8_t s){ ui::show_tutorial_filter(s); }
void nav_settings()        { ui::show_settings(); }
void nav_time_setter()     { ui::show_time_setter(); }
void nav_brightness_picker() { ui::show_brightness_picker(); }
void nav_default_mode_picker() { ui::show_default_mode_picker(); }
void nav_maintenance()     { ui::show_maintenance(); }
void nav_wifi_settings()   { ui::show_wifi_settings(); }
void nav_wifi_provision()  { zeus::net::start_provisioning(); ui::show_wifi_provision(); }
void nav_wifi_result(bool success) { ui::show_wifi_result(success); }

void hold_tick(bool pressed) {
  if (TOUCH_PRESS_EMULATES_BUTTON && !hw::touch::pressed()) {
    hw::io::force_button(false);
  }

  ui::ScreenId s = ui::current_screen();
  bool on_mode = (s == ui::ScreenId::ModeSelect);
  bool on_hold = (s == ui::ScreenId::Hold);
  if (!on_mode && !on_hold) { hold_active = false; hold_p = 0; return; }

  if (pressed) {
    if (!hold_active) { hold_active = true; hold_started_ms = millis(); }
    hold_p = (float)(millis() - hold_started_ms) / (float)HOLD_TO_START_MS;
    if (hold_p > 1.0f) hold_p = 1.0f;
    if (on_mode && hold_p > 0.02f) nav_hold();
    if (on_hold) {
      ui::set_hold_progress_ui(hold_p);
      if (hold_p >= 1.0f) {
        hold_active = false; hold_p = 0;
        cycle::start(*ui::selected_profile());
        nav_cycle();
      }
    }
  } else {
    if (hold_active) {
      hold_active = false; hold_p = 0;
      if (on_hold) nav_mode_select();
    }
  }
}
float hold_progress() { return hold_p; }

void tick() {
  // React to wifi provisioning outcomes whenever they fire — even if the user
  // navigated away mid-provision, we want to consume the flag so it doesn't leak.
  if (zeus::net::consume_succeeded()) {
    if (ui::current_screen() == ui::ScreenId::WifiProvision) nav_wifi_result(true);
  }
  if (zeus::net::consume_failed()) {
    if (ui::current_screen() == ui::ScreenId::WifiProvision) nav_wifi_result(false);
  }

  if (ui::current_screen() == ui::ScreenId::Boot) {
    if (millis() - boot_ms >= BOOT_SPLASH_MS) nav_menu();
    return;
  }
  auto st = cycle::status();
  if (st.phase != last_cycle_phase) {
    last_cycle_phase = st.phase;
    if (st.phase == cycle::Phase::Complete) {
      if (ui::current_screen() == ui::ScreenId::AbortCountdown) {
        nav_menu(); cycle::acknowledge_complete();
      } else {
        nav_complete();
      }
    }
    if (st.phase == cycle::Phase::Purge && st.abort_reason != cycle::AbortReason::None
        && ui::current_screen() != ui::ScreenId::AbortCountdown) {
      ui::show_abort_countdown();
    }
  }
  ui::tick_active_screen();
}

} // namespace zeus::state
