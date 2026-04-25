// Cleaning cycle state machine.
//   IDLE → DRYING → (FILL → STEEP → SCRUB) × loop_count → PURGE → COMPLETE → IDLE
// Interlocks: lid open / filter out / fan fault → ozone off, force PURGE, record reason.
#ifndef ZEUSDISPLAY_STATE_CYCLE_H
#define ZEUSDISPLAY_STATE_CYCLE_H

#pragma once
#include <Arduino.h>
#include "config.h"

namespace zeus::cycle {

enum class Phase : uint8_t { Idle, Drying, Fill, Steep, Scrub, Purge, Complete };
enum class AbortReason : uint8_t { None, UserAbort, LidOpen, FilterOut, FanFault };

struct Status {
  Phase               phase;
  AbortReason         abort_reason;
  const CycleProfile* profile;
  uint32_t            loops_done;
  uint32_t            phase_started_ms;
  uint32_t            phase_duration_s;
  uint32_t            total_elapsed_s;
  uint32_t            total_duration_s;
  bool                active;
};

void begin();
void tick();
void start(const CycleProfile& profile);
void cancel_immediate();
void user_abort();
void acknowledge_complete();
Status   status();
uint32_t phase_remaining_s();
uint32_t total_remaining_s();
void force_phase(Phase p);

} // namespace zeus::cycle

#endif  // ZEUSDISPLAY_STATE_CYCLE_H
