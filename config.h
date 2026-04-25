// Zeus StinkBoxController v1.3 — single source of truth for timings, pins, overrides.
#ifndef ZEUSDISPLAY_CONFIG_H
#define ZEUSDISPLAY_CONFIG_H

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

extern CycleProfile CYCLE_QUICK;      // ≈45 min
extern CycleProfile CYCLE_STANDARD;   // ≈3 hr
extern CycleProfile CYCLE_DEEP;       // ≈8 hr

inline uint32_t cycle_total_s(const CycleProfile& p) {
  return p.drying_s + (p.fill_s + p.steep_s + p.scrub_s) * p.loop_count + p.purge_s;
}

// ───────────────────────── UI timings (ms unless noted) ─────────────────────────
constexpr uint32_t HOLD_TO_START_MS   = 2000;
constexpr uint32_t BOOT_SPLASH_MS     = 1600;
constexpr uint32_t ABORT_ENABLE_DELAY_MS = 3000;
constexpr uint32_t ABORT_DISABLE_FINAL_MINUTES = 10;
constexpr uint32_t ABORT_PURGE_S      = 300;
constexpr uint32_t IDLE_DIM_MS        = 30000;
constexpr uint8_t  BACKLIGHT_DUTY     = 220;
constexpr uint8_t  BACKLIGHT_DIM_DUTY = 64;

// ───────────────────────── Fan PWM ─────────────────────────
constexpr uint32_t FAN_PWM_HZ       = 25000;
constexpr uint8_t  FAN_PWM_BITS     = 8;
constexpr uint8_t  FAN_CIRC_DUTY    = 200;
constexpr uint8_t  FAN_FILTER_DUTY  = 255;

// ───────────────────────── Button LED ─────────────────────────
constexpr uint32_t LED_PULSE_PERIOD_MS = 2200;
constexpr uint8_t  LED_PULSE_MIN_DUTY  = 18;
constexpr uint8_t  LED_PULSE_MAX_DUTY  = 200;
constexpr uint8_t  LED_STEADY_DUTY     = 255;
constexpr uint32_t LED_PWM_HZ          = 5000;
constexpr uint8_t  LED_PWM_BITS        = 8;

// ───────────────────────── LED strips (inside the cabinet) ─────────────────────────
constexpr uint8_t  STRIPS_DUTY_CYCLE   = 255;
constexpr uint32_t STRIPS_PWM_HZ       = 5000;
constexpr uint8_t  STRIPS_PWM_BITS     = 8;

// ───────────────────────── Sensors ─────────────────────────
constexpr uint32_t LID_DEBOUNCE_MS      = 50;
constexpr uint32_t FILTER_DEBOUNCE_MS   = 100;
constexpr bool     LID_CLOSED_LOGIC     = false;
constexpr bool     FILTER_IN_LOGIC      = false;
constexpr uint32_t BUTTON_DEBOUNCE_MS   = 25;
constexpr bool     TOUCH_PRESS_EMULATES_BUTTON = true;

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

extern bool overrideLid;
extern bool overrideFilter;
extern bool overrideFanFault;
extern bool overrideOzoneSafety;

extern uint8_t uiBrightnessDuty;
extern uint8_t defaultModeIndex;
extern uint32_t persistedClockStartMinutes;

void load_persisted_settings();
void save_brightness_setting(uint8_t duty);
void save_default_mode_setting(uint8_t mode_idx);
void save_clock_setting(uint32_t total_minutes);

// ───────────────────────── Wi-Fi / phone (provisioned at runtime) ─────────────────────────
// Stored in NVS namespace "zeus_net". Read via getters at boot or on demand.
constexpr size_t WIFI_SSID_MAX_LEN = 33;     // 32 + nul
constexpr size_t WIFI_PASS_MAX_LEN = 65;     // WPA2 max + nul
constexpr size_t PHONE_MAX_LEN     = 20;     // E.164 incl. nul
constexpr const char* SOFTAP_SSID  = "Zeus-Setup";
constexpr uint32_t PROVISION_TIMEOUT_MS = 3UL * 60UL * 1000UL;

bool load_wifi_credentials(char* ssid, size_t ssid_n, char* pass, size_t pass_n);
bool load_phone_number(char* phone, size_t phone_n);
void save_wifi_and_phone(const char* ssid, const char* pass, const char* phone);
void clear_wifi_and_phone();
bool has_saved_wifi();

// ───────────────────────── Twilio (build-time secrets) ─────────────────────────
// Override these in build_flags or a private header — defaults are placeholders.
#ifndef TWILIO_ACCOUNT_SID
  #define TWILIO_ACCOUNT_SID  "ACXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"
#endif
#ifndef TWILIO_AUTH_TOKEN
  #define TWILIO_AUTH_TOKEN   "your_auth_token_here"
#endif
#ifndef TWILIO_FROM_NUMBER
  #define TWILIO_FROM_NUMBER  "+15555550123"
#endif
constexpr const char* TWILIO_CYCLE_DONE_BODY =
  "Your Zeus cycle is complete \xE2\x80\x94 your gear is fresh.";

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

constexpr int PIN_HALL_LID    = 47;
constexpr int PIN_HALL_FILTER = 14;

// ───────────────────────── LEDC channel map ─────────────────────────
constexpr uint8_t LEDC_CH_BACKLIGHT = 0;
constexpr uint8_t LEDC_CH_FAN_CIRC  = 1;
constexpr uint8_t LEDC_CH_FAN_FIL   = 2;
constexpr uint8_t LEDC_CH_BTN_LED   = 3;
constexpr uint8_t LEDC_CH_STRIPS    = 4;

#endif  // ZEUSDISPLAY_CONFIG_H
