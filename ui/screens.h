#pragma once
#include "lv_conf_setup.h"
#include <lvgl.h>
#include "config.h"
#include "state/cycle.h"

namespace zeus::ui {

enum class ScreenId : uint8_t {
  Boot, Menu, ModeSelect, Hold, InCycle, Complete,
  AbortConfirm, AbortCountdown,
  Error,
  InfoHub, Onboarding, TutorialFilter,
  Settings, TimeSetter, BrightnessPicker, DefaultModePicker, Maintenance,
  WifiSettings, WifiProvision, WifiResult,
};

enum class ErrorKind : uint8_t { FilterMissing, LidNotClosed, FanFault, FilterLife };

void show_boot();
void show_menu();
void show_mode_select(uint8_t index = 1);
void show_hold();
void show_cycle();
void show_complete();
void show_abort_confirm();
void show_abort_countdown();
void show_error(ErrorKind kind);
void show_info_hub();
void show_onboarding(uint8_t step = 0);
void show_tutorial_filter(uint8_t step = 1);
void show_settings();
void show_time_setter();
void show_brightness_picker();
void show_default_mode_picker();
void show_maintenance();
void show_wifi_settings();
void show_wifi_provision();
void show_wifi_result(bool success);
void init_clock_from_persisted();

void tick_active_screen();
void set_hold_progress_ui(float progress);

uint8_t             selected_mode_index();
void                set_selected_mode_index(uint8_t idx);
const CycleProfile* selected_profile();
ScreenId            current_screen();

} // namespace zeus::ui
