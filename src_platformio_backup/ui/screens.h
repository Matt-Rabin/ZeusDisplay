// All Zeus UI screens. Each show_* function builds its LVGL screen and loads it.
#pragma once
#include <lvgl.h>
#include "../config.h"
#include "../state/cycle.h"

namespace zeus::ui {

enum class ScreenId : uint8_t {
  Boot, Menu, ModeSelect, Hold, InCycle, Complete,
  AbortConfirm, AbortCountdown,
  Error,
  InfoHub, Onboarding, TutorialFilter,
  Settings, TimeSetter, Maintenance,
};

enum class ErrorKind : uint8_t {
  FilterMissing, LidNotClosed, FanFault, FilterLife,
};

struct AbortCtx {
  uint16_t purge_minutes;      // shown in confirm modal
};

// Top-level navigation API used by app_state.
void show_boot();
void show_menu();
void show_mode_select(uint8_t index = 1);       // 0=Quick, 1=Standard, 2=Deep
void show_hold();
void show_cycle();
void show_complete();
void show_abort_confirm();
void show_abort_countdown();
void show_error(ErrorKind kind);
void show_info_hub();
void show_onboarding(uint8_t step = 0);         // 0..3
void show_tutorial_filter(uint8_t step = 1);    // 1..4
void show_settings();
void show_time_setter();
void show_maintenance();

// Live updates for screens that tick.
void tick_active_screen();                       // refresh dynamic fields (cycle ring, time, etc.)
void set_hold_progress_ui(float progress);       // while on Hold screen

// The mode currently selected on the carousel. Persists across navigation.
uint8_t  selected_mode_index();
void     set_selected_mode_index(uint8_t idx);
const CycleProfile* selected_profile();

// Navigation state (used by app_state).
ScreenId current_screen();

} // namespace zeus::ui
