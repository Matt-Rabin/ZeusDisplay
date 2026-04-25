// Cleaning cycle state machine.
//   IDLE → DRYING → (FILL → STEEP → SCRUB) × loop_count → PURGE → COMPLETE → IDLE
// Interlocks: lid open / filter out / fan fault → ozone off, force PURGE, record reason.
#pragma once
#include <Arduino.h>
#include "../config.h"

namespace zeus::cycle {

enum class Phase : uint8_t {
  Idle,
  Drying,
  Fill,
  Steep,
  Scrub,
  Purge,
  Complete,
};

enum class AbortReason : uint8_t {
  None,
  UserAbort,
  LidOpen,
  FilterOut,
  FanFault,
};

struct Status {
  Phase          phase;
  AbortReason    abort_reason;
  const CycleProfile* profile;
  uint32_t       loops_done;       // [0, profile->loop_count]
  uint32_t       phase_started_ms;
  uint32_t       phase_duration_s; // seconds configured for current phase
  uint32_t       total_elapsed_s;
  uint32_t       total_duration_s;
  bool           active;           // phase != Idle && phase != Complete
};

void begin();                      // call once in setup
void tick();                       // call every loop

void start(const CycleProfile& profile);
void user_abort();                 // confirm modal says "Abort"
void acknowledge_complete();       // user acks the Complete screen → back to Idle

Status status();
uint32_t phase_remaining_s();      // seconds left in current phase
uint32_t total_remaining_s();      // seconds left in entire cycle (abort shortens this)

// Bypass for integration tests.
void force_phase(Phase p);

} // namespace zeus::cycle
