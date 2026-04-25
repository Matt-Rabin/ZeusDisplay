// Zeus StinkBoxController v1.3 — single source of truth for timings, pins, overrides.
#pragma once
#include <Arduino.h>

// ───────────────────────── Cleaning cycle profiles (seconds) ─────────────────────────
struct CycleProfile {
  const char* name;
  const char* desc;           // short description shown on mode card
  uint32_t drying_s;          // initial drying step (fans only, no ozone)
  uint32_t fill_s;            // circulation fan + ozone generator
  uint32_t steep_s;           // circulation fan only
  uint32_t scrub_s;           // filter fan only
  uint32_t loop_count;        // # of fill/steep/scrub iterations
  uint32_t purge_s;           // final purge (both fans, ozone OFF)
};

// Totals are approximate — sum = drying + (fill+steep+scrub)*loop + purge
extern CycleProfile CYCLE_QUICK;      // ≈45 min
extern CycleProfile CYCLE_STANDARD;   // ≈3 hr
extern CycleProfile CYCLE_DEEP;       // ≈8 hr

inline uint32_t cycle_total_s(const CycleProfile& p) {
  return p.drying_s + (p.fill_s + p.steep_s + p.scrub_s) * p.loop_count + p.purge_s;
}

// ───────────────────────── UI timings (ms unless noted) ─────────────────────────
constexpr uint32_t HOLD_TO_START_MS   = 2000;    // button-hold required to start cycle
constexpr uint32_t BOOT_SPLASH_MS     = 1600;
constexpr uint32_t ABORT_PURGE_S      = 300;     // 5 min purge on user abort
constexpr uint32_t IDLE_DIM_MS        = 30000;   // backlight dims after this idle
constexpr uint8_t  BACKLIGHT_DUTY     = 220;
constexpr uint8_t  BACKLIGHT_DIM_DUTY = 64;

// ───────────────────────── Fan PWM ─────────────────────────
constexpr uint32_t FAN_PWM_HZ       = 25000;
constexpr uint8_t  FAN_PWM_BITS     = 8;
constexpr uint8_t  FAN_CIRC_DUTY    = 200;       // 0..255
constexpr uint8_t  FAN_FILTER_DUTY  = 255;

// ───────────────────────── Button LED ─────────────────────────
constexpr uint32_t LED_PULSE_PERIOD_MS = 2200;   // sin pulse period on mode-select
constexpr uint8_t  LED_PULSE_MIN_DUTY  = 18;
constexpr uint8_t  LED_PULSE_MAX_DUTY  = 200;
constexpr uint8_t  LED_STEADY_DUTY     = 255;    // steady during running cycle
constexpr uint32_t LED_PWM_HZ          = 5000;
constexpr uint8_t  LED_PWM_BITS        = 8;

// ───────────────────────── LED strips (inside the cabinet) ─────────────────────────
constexpr uint8_t  STRIPS_DUTY_CYCLE   = 255;    // full on while cycle running
constexpr uint32_t STRIPS_PWM_HZ       = 5000;
constexpr uint8_t  STRIPS_PWM_BITS     = 8;

// ───────────────────────── Sensors ─────────────────────────
// Hall sensors: open-collector A3144 with external divider → LOW when magnet present.
constexpr uint32_t LID_DEBOUNCE_MS      = 50;
constexpr uint32_t FILTER_DEBOUNCE_MS   = 100;
constexpr bool     LID_CLOSED_LOGIC     = false; // signal LOW == magnet present == lid closed
constexpr bool     FILTER_IN_LOGIC      = false; // signal LOW == magnet present == filter inserted
constexpr uint32_t BUTTON_DEBOUNCE_MS   = 25;

// ───────────────────────── Override defaults (compile-time) ─────────────────────────
#ifndef DEFAULT_OVERRIDE_LID
  #define DEFAULT_OVERRIDE_LID            false
#endif
#ifndef DEFAULT_OVERRIDE_FILTER
  #define DEFAULT_OVERRIDE_FILTER         false
#endif
#ifndef DEFAULT_OVERRIDE_FAN_FAULT
  #define DEFAULT_OVERRIDE_FAN_FAULT      false
#endif
#ifndef DEFAULT_OVERRIDE_OZONE_SAFETY
  #define DEFAULT_OVERRIDE_OZONE_SAFETY   false
#endif

// Runtime-mutable (toggle via serial console).
extern bool overrideLid;
extern bool overrideFilter;
extern bool overrideFanFault;
extern bool overrideOzoneSafety;

// ───────────────────────── Pins (StinkBoxController v1.3) ─────────────────────────
constexpr int PIN_LCD_CS      = 4;
constexpr int PIN_LCD_RST     = 5;
constexpr int PIN_LCD_DC      = 1;
constexpr int PIN_LCD_MOSI    = 2;
constexpr int PIN_LCD_SCK     = 42;
constexpr int PIN_LCD_BL      = 41;

constexpr int PIN_CTP_SCL     = 40;
constexpr int PIN_CTP_SDA     = 39;
constexpr int PIN_CTP_INT     = 38;

constexpr int PIN_LED_STRIPS  = 6;
constexpr int PIN_BUTTON      = 7;
constexpr int PIN_BTN_LED     = 15;

constexpr int PIN_FAN_CIRC    = 10;
constexpr int PIN_FAN_FILTER  = 11;
constexpr int PIN_OZONE       = 21;

constexpr int PIN_HALL_LID    = 47;   // Hall sensor 1 (lid slot)
constexpr int PIN_HALL_FILTER = 14;   // Hall sensor 2 (filter slot)

// ───────────────────────── LEDC channel map ─────────────────────────
// ESP32 LEDC has 8 channels on high-speed + 8 on low-speed. We only need 4.
constexpr uint8_t LEDC_CH_BACKLIGHT = 0;
constexpr uint8_t LEDC_CH_FAN_CIRC  = 1;
constexpr uint8_t LEDC_CH_FAN_FIL   = 2;
constexpr uint8_t LEDC_CH_BTN_LED   = 3;
constexpr uint8_t LEDC_CH_STRIPS    = 4;
