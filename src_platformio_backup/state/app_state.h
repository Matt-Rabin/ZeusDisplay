// Top-level UI state machine. Screens call these when their buttons are pressed;
// hardware events (button hold / cycle complete / sensor alarms) also feed in here.
#pragma once
#include <stdint.h>

namespace zeus::state {

void begin();        // call once in setup()
void tick();         // call every loop — drives hold timer, auto-advances cycle screens

// Navigation entry points — the UI and cycle code invoke these.
void nav_boot();
void nav_menu();
void nav_mode_select();
void nav_hold();
void nav_cycle();
void nav_complete();
void nav_abort_confirm();
void nav_abort_countdown();
void nav_error(uint8_t kind);       // kind: 0 filter missing, 1 lid, 2 fan, 3 filter low
void nav_info_hub();
void nav_onboarding(uint8_t step);
void nav_tutorial_filter(uint8_t step);
void nav_settings();
void nav_time_setter();
void nav_maintenance();

// Hardware-driven helpers.
void  hold_tick(bool pressed);      // called each loop with debounced button state
float hold_progress();              // 0..1

} // namespace zeus::state
