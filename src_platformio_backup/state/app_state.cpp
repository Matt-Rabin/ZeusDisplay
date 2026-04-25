#include "app_state.h"
#include "cycle.h"
#include "../ui/screens.h"
#include "../hardware/io.h"
#include "../hardware/hall.h"
#include "../hardware/button_led.h"
#include "../config.h"
#include <Arduino.h>

namespace zeus::state {

namespace ui  = zeus::ui;
namespace hw  = zeus::hw;

static uint32_t boot_ms        = 0;
static uint32_t hold_started_ms = 0;
static bool     hold_active     = false;
static float    hold_p          = 0.0f;
static cycle::Phase last_cycle_phase = cycle::Phase::Idle;

void begin() {
  boot_ms = millis();
  ui::show_boot();
}

// ──────────────────── Navigation ────────────────────
void nav_boot()             { ui::show_boot(); }
void nav_menu()             { ui::show_menu(); }
void nav_mode_select()      { ui::show_mode_select(ui::selected_mode_index()); }
void nav_hold()             { ui::show_hold(); }
void nav_cycle()            { ui::show_cycle(); }
void nav_complete()         { ui::show_complete(); }
void nav_abort_confirm()    { ui::show_abort_confirm(); }
void nav_abort_countdown()  {
  cycle::user_abort();
  ui::show_abort_countdown();
}
void nav_error(uint8_t kind){
  ui::show_error((ui::ErrorKind)kind);
}
void nav_info_hub()         { ui::show_info_hub(); }
void nav_onboarding(uint8_t step)     { ui::show_onboarding(step); }
void nav_tutorial_filter(uint8_t step){ ui::show_tutorial_filter(step); }
void nav_settings()         { ui::show_settings(); }
void nav_time_setter()      { ui::show_time_setter(); }
void nav_maintenance()      { ui::show_maintenance(); }

// ──────────────────── Hold-to-start ────────────────────
void hold_tick(bool pressed) {
  // Only engage when on Mode Select (or Hold, while still held).
  ui::ScreenId s = ui::current_screen();
  bool on_mode = (s == ui::ScreenId::ModeSelect);
  bool on_hold = (s == ui::ScreenId::Hold);
  if (!on_mode && !on_hold) { hold_active = false; hold_p = 0; return; }

  if (pressed) {
    if (!hold_active) {
      hold_active     = true;
      hold_started_ms = millis();
    }
    uint32_t e = millis() - hold_started_ms;
    hold_p = (float)e / (float)HOLD_TO_START_MS;
    if (hold_p >= 1.0f) hold_p = 1.0f;

    if (on_mode && hold_p > 0.02f) {
      nav_hold();                      // transition visual
    }
    if (on_hold) {
      ui::set_hold_progress_ui(hold_p);
      if (hold_p >= 1.0f) {
        hold_active = false;
        hold_p = 0;
        cycle::start(*ui::selected_profile());
        nav_cycle();
      }
    }
  } else {
    if (hold_active) {
      hold_active = false;
      hold_p = 0;
      if (on_hold) {                   // user released early → back to mode select
        nav_mode_select();
      }
    }
  }
}
float hold_progress() { return hold_p; }

// ──────────────────── Tick ────────────────────
void tick() {
  // Boot splash auto-advance.
  if (ui::current_screen() == ui::ScreenId::Boot) {
    if (millis() - boot_ms >= BOOT_SPLASH_MS) nav_menu();
    return;
  }

  // Cycle-driven screen transitions.
  auto st = cycle::status();
  if (st.phase != last_cycle_phase) {
    last_cycle_phase = st.phase;
    if (st.phase == cycle::Phase::Complete) {
      // Only auto-show complete if we aren't already on an abort countdown (user abort finished
      // earlier via a different branch; purge ends here too though).
      if (ui::current_screen() == ui::ScreenId::AbortCountdown) {
        // Return to main menu after an aborted purge completes.
        nav_menu();
        cycle::acknowledge_complete();
      } else {
        nav_complete();
      }
    }
    if (st.phase == cycle::Phase::Purge && st.abort_reason != cycle::AbortReason::None
        && ui::current_screen() != ui::ScreenId::AbortCountdown) {
      // Interlock-triggered purge: show the countdown UI (which also reflects the reason).
      ui::show_abort_countdown();
    }
  }

  ui::tick_active_screen();
}

} // namespace zeus::state
