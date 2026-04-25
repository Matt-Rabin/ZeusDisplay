#include "cycle.h"
#include "hardware/io.h"
#include "hardware/hall.h"
#include "hardware/button_led.h"
#include "net/twilio.h"

namespace zeus::cycle {

namespace hw = zeus::hw;
using LedMode = hw::button_led::Mode;

static Status g = {
  .phase = Phase::Idle,
  .abort_reason = AbortReason::None,
  .profile = nullptr,
  .loops_done = 0,
  .phase_started_ms = 0,
  .phase_duration_s = 0,
  .total_elapsed_s  = 0,
  .total_duration_s = 0,
  .active = false,
};

static void apply_actuators(Phase p) {
  switch (p) {
    case Phase::Idle:
    case Phase::Complete:
      hw::io::set_ozone(false); hw::io::fan_circulation(false);
      hw::io::fan_filter(false); hw::io::set_strips(false);
      hw::button_led::set_mode(LedMode::Off); break;
    case Phase::Drying:
      hw::io::set_ozone(false); hw::io::fan_circulation(true);
      hw::io::fan_filter(true); hw::io::set_strips(true);
      hw::button_led::set_mode(LedMode::Steady); break;
    case Phase::Fill:
      hw::io::fan_circulation(true); hw::io::fan_filter(false);
      hw::io::set_strips(true); hw::io::set_ozone(true);
      hw::button_led::set_mode(LedMode::Steady); break;
    case Phase::Steep:
      hw::io::set_ozone(false); hw::io::fan_circulation(true);
      hw::io::fan_filter(false); hw::io::set_strips(true);
      hw::button_led::set_mode(LedMode::Steady); break;
    case Phase::Scrub:
      hw::io::set_ozone(false); hw::io::fan_circulation(false);
      hw::io::fan_filter(true); hw::io::set_strips(true);
      hw::button_led::set_mode(LedMode::Steady); break;
    case Phase::Purge:
      hw::io::set_ozone(false); hw::io::fan_circulation(true);
      hw::io::fan_filter(true); hw::io::set_strips(false);
      hw::button_led::set_mode(LedMode::Steady); break;
  }
}

static void enter(Phase p) {
  g.phase = p;
  g.phase_started_ms = millis();
  g.active = (p != Phase::Idle && p != Phase::Complete);
  if (!g.profile) {
    g.phase_duration_s = 0;
  } else {
    switch (p) {
      case Phase::Drying:   g.phase_duration_s = g.profile->drying_s; break;
      case Phase::Fill:     g.phase_duration_s = g.profile->fill_s;   break;
      case Phase::Steep:    g.phase_duration_s = g.profile->steep_s;  break;
      case Phase::Scrub:    g.phase_duration_s = g.profile->scrub_s;  break;
      case Phase::Purge:    g.phase_duration_s = (g.abort_reason == AbortReason::None)
                                                   ? g.profile->purge_s : ABORT_PURGE_S; break;
      default:              g.phase_duration_s = 0; break;
    }
  }
  apply_actuators(p);
  Serial.printf("[cycle] -> %s (%us)\n",
    p==Phase::Idle?"IDLE":p==Phase::Drying?"DRYING":p==Phase::Fill?"FILL":
    p==Phase::Steep?"STEEP":p==Phase::Scrub?"SCRUB":
    p==Phase::Purge?"PURGE":"COMPLETE", (unsigned)g.phase_duration_s);
}

static void emergency_purge(AbortReason r) {
  if (g.abort_reason == AbortReason::None) g.abort_reason = r;
  hw::io::set_ozone(false);
  enter(Phase::Purge);
}

void begin()  { enter(Phase::Idle); }

void start(const CycleProfile& profile) {
  g.profile = &profile; g.loops_done = 0;
  g.abort_reason = AbortReason::None; g.total_elapsed_s = 0;
  g.total_duration_s = cycle_total_s(profile);
  enter(Phase::Drying);
}

void cancel_immediate() {
  g.profile = nullptr;
  g.loops_done = 0;
  g.abort_reason = AbortReason::None;
  g.total_elapsed_s = 0;
  g.total_duration_s = 0;
  enter(Phase::Idle);
}

void user_abort()          { if (g.active) emergency_purge(AbortReason::UserAbort); }
void acknowledge_complete(){ if (g.phase == Phase::Complete) enter(Phase::Idle); }
void force_phase(Phase p)  { enter(p); }

static uint32_t phase_elapsed_s() { return (millis() - g.phase_started_ms) / 1000; }

uint32_t phase_remaining_s() {
  if (!g.active || g.phase_duration_s == 0) return 0;
  uint32_t e = phase_elapsed_s();
  return (e >= g.phase_duration_s) ? 0 : (g.phase_duration_s - e);
}

uint32_t total_remaining_s() {
  if (g.phase == Phase::Purge && g.abort_reason != AbortReason::None) return phase_remaining_s();
  if (!g.profile || !g.active) return 0;
  uint32_t left = phase_remaining_s();
  uint32_t lr;
  switch (g.phase) {
    case Phase::Drying:
      left += g.profile->loop_count * (g.profile->fill_s + g.profile->steep_s + g.profile->scrub_s);
      left += g.profile->purge_s; break;
    case Phase::Fill:
      lr = g.profile->loop_count - g.loops_done - 1;
      left += g.profile->steep_s + g.profile->scrub_s;
      left += lr * (g.profile->fill_s + g.profile->steep_s + g.profile->scrub_s);
      left += g.profile->purge_s; break;
    case Phase::Steep:
      lr = g.profile->loop_count - g.loops_done - 1;
      left += g.profile->scrub_s;
      left += lr * (g.profile->fill_s + g.profile->steep_s + g.profile->scrub_s);
      left += g.profile->purge_s; break;
    case Phase::Scrub:
      lr = g.profile->loop_count - g.loops_done - 1;
      left += lr * (g.profile->fill_s + g.profile->steep_s + g.profile->scrub_s);
      left += g.profile->purge_s; break;
    default: break;
  }
  return left;
}

Status status() {
  Status s = g;
  s.total_elapsed_s = (g.total_duration_s > total_remaining_s())
                        ? (g.total_duration_s - total_remaining_s()) : 0;
  return s;
}

void tick() {
  if (!g.active) return;
  if (g.abort_reason == AbortReason::None) {
    if (!hw::hall::lid_closed())      { emergency_purge(AbortReason::LidOpen);   return; }
    if (!hw::hall::filter_inserted()) { emergency_purge(AbortReason::FilterOut); return; }
    if (hw::io::fan_fault() && !overrideFanFault) {
      emergency_purge(AbortReason::FanFault); return;
    }
  }
  if (phase_remaining_s() != 0) return;
  switch (g.phase) {
    case Phase::Drying: enter(Phase::Fill); break;
    case Phase::Fill:   enter(Phase::Steep); break;
    case Phase::Steep:  enter(Phase::Scrub); break;
    case Phase::Scrub:
      g.loops_done++;
      if (g.loops_done < g.profile->loop_count) enter(Phase::Fill);
      else                                       enter(Phase::Purge);
      break;
    case Phase::Purge:
      enter(Phase::Complete);
      if (g.abort_reason == AbortReason::None) {
        zeus::net::twilio::notify_cycle_complete();
      }
      break;
    default: break;
  }
}

} // namespace zeus::cycle
