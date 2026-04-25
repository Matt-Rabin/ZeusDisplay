#include "hall.h"
#include "config.h"

namespace zeus::hw::hall {

struct Debouncer { uint32_t last_change; bool stable; bool pending; };
static Debouncer lid{0, false, false};
static Debouncer fil{0, false, false};

static void update(Debouncer& d, bool raw, uint32_t debounce_ms) {
  uint32_t now = millis();
  if (raw != d.pending) { d.pending = raw; d.last_change = now; }
  if ((now - d.last_change) > debounce_ms && d.stable != d.pending) d.stable = d.pending;
}

void begin() {
  pinMode(PIN_HALL_LID, INPUT);
  pinMode(PIN_HALL_FILTER, INPUT);
  lid.stable = lid.pending = (digitalRead(PIN_HALL_LID)    == LOW) ^ LID_CLOSED_LOGIC;
  fil.stable = fil.pending = (digitalRead(PIN_HALL_FILTER) == LOW) ^ FILTER_IN_LOGIC;
}

void tick() {
  update(lid, (digitalRead(PIN_HALL_LID)    == LOW) ^ LID_CLOSED_LOGIC, LID_DEBOUNCE_MS);
  update(fil, (digitalRead(PIN_HALL_FILTER) == LOW) ^ FILTER_IN_LOGIC,  FILTER_DEBOUNCE_MS);
}

bool raw_lid()         { return lid.stable; }
bool raw_filter()      { return fil.stable; }
bool lid_closed()      { return lid.stable || overrideLid; }
bool filter_inserted() { return fil.stable || overrideFilter; }

} // namespace zeus::hw::hall
