#pragma once
#include <stdint.h>

namespace zeus::state {
  void begin();
  void tick();
  void nav_boot(); void nav_menu(); void nav_mode_select();
  void nav_hold(); void nav_cycle(); void nav_complete();
  void nav_abort_request();
  void nav_abort_execute();
  void nav_abort_confirm(); void nav_abort_countdown();
  void nav_error(uint8_t kind);
  void nav_info_hub();
  void nav_onboarding(uint8_t step);
  void nav_tutorial_filter(uint8_t step);
  void nav_settings(); void nav_time_setter(); void nav_brightness_picker();
  void nav_default_mode_picker(); void nav_maintenance();
  void nav_wifi_settings(); void nav_wifi_provision(); void nav_wifi_result(bool success);
  void  hold_tick(bool pressed);
  float hold_progress();
}
