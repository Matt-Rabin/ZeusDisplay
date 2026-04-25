#include "console.h"
#include "config.h"
#include "state/cycle.h"
#include "state/app_state.h"
#include "hardware/hall.h"
#include "hardware/io.h"
#include <Arduino.h>
#include <ctype.h>
#include <string.h>

namespace zeus::console {

static char line_buf[96];
static size_t line_len = 0;

static const char* HELP_TEXT =
  "commands:\n"
  "  help\n"
  "  state\n"
  "  sensors\n"
  "  abort\n"
  "  override                         (print all)\n"
  "  override lid|filter|fan <on|off>\n"
  "  override ozone on|off            (unsafe; use only for bench tests)\n";

static void print_overrides() {
  Serial.printf("overrides: lid=%s filter=%s fan=%s ozone_safety=%s\n",
                overrideLid ? "ON" : "off",
                overrideFilter ? "ON" : "off",
                overrideFanFault ? "ON" : "off",
                overrideOzoneSafety ? "ON" : "off");
}

static bool parse_onoff(const char* s, bool& out) {
  if (!s) return false;
  if (!strcasecmp(s, "on") || !strcmp(s, "1"))  { out = true;  return true; }
  if (!strcasecmp(s, "off") || !strcmp(s, "0")) { out = false; return true; }
  return false;
}

static const char* phase_name(zeus::cycle::Phase p) {
  using P = zeus::cycle::Phase;
  switch (p) {
    case P::Idle:     return "IDLE";
    case P::Drying:   return "DRYING";
    case P::Fill:     return "FILL";
    case P::Steep:    return "STEEP";
    case P::Scrub:    return "SCRUB";
    case P::Purge:    return "PURGE";
    case P::Complete: return "COMPLETE";
  }
  return "?";
}

static void handle_line(char* line) {
  // tokenize
  char* argv[4] = {nullptr};
  int argc = 0;
  char* p = line;
  while (*p && argc < 4) {
    while (*p == ' ' || *p == '\t') *p++ = '\0';
    if (!*p) break;
    argv[argc++] = p;
    while (*p && *p != ' ' && *p != '\t') p++;
  }
  if (*p) *p = '\0';
  if (argc == 0) return;

  if (!strcmp(argv[0], "help")) {
    Serial.print(HELP_TEXT);
  } else if (!strcmp(argv[0], "state")) {
    auto s = zeus::cycle::status();
    Serial.printf("phase=%s elapsed=%us remain=%us total=%us\n",
                  phase_name(s.phase),
                  (unsigned)s.total_elapsed_s,
                  (unsigned)zeus::cycle::total_remaining_s(),
                  (unsigned)s.total_duration_s);
  } else if (!strcmp(argv[0], "sensors")) {
    Serial.printf("lid raw=%d debounced=%d closed=%d\n",
      (int)zeus::hw::hall::raw_lid(),
      (int)zeus::hw::hall::raw_lid(),
      (int)zeus::hw::hall::lid_closed());
    Serial.printf("filter raw=%d debounced=%d in=%d\n",
      (int)zeus::hw::hall::raw_filter(),
      (int)zeus::hw::hall::raw_filter(),
      (int)zeus::hw::hall::filter_inserted());
    Serial.printf("button pressed=%d ozone_on=%d\n",
      (int)zeus::hw::io::button_pressed(),
      (int)zeus::hw::io::ozone_is_on());
  } else if (!strcmp(argv[0], "abort")) {
    zeus::cycle::user_abort();
    Serial.println("user abort requested");
  } else if (!strcmp(argv[0], "override")) {
    if (argc == 1) { print_overrides(); return; }
    if (argc < 3) { Serial.println("usage: override <lid|filter|fan|ozone> <on|off>"); return; }
    bool v;
    if (!parse_onoff(argv[2], v)) { Serial.println("expected on|off"); return; }
    if (!strcmp(argv[1], "lid"))         overrideLid = v;
    else if (!strcmp(argv[1], "filter")) overrideFilter = v;
    else if (!strcmp(argv[1], "fan"))    overrideFanFault = v;
    else if (!strcmp(argv[1], "ozone"))  overrideOzoneSafety = v;
    else { Serial.println("unknown override target"); return; }
    print_overrides();
  } else {
    Serial.println("unknown command — try 'help'");
  }
}

void begin() {
  Serial.println("[console] ready — type 'help'");
}

void poll() {
  while (Serial.available()) {
    int c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line_buf[line_len] = '\0';
      if (line_len > 0) handle_line(line_buf);
      line_len = 0;
    } else if (line_len < sizeof(line_buf) - 1) {
      line_buf[line_len++] = (char)c;
    }
  }
}

} // namespace zeus::console
