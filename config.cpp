#include "config.h"
#include <Preferences.h>

CycleProfile CYCLE_QUICK    { "Quick",    "Rapid freshen-up for light use",  60,  90,  30,  60, 10, 180 };
CycleProfile CYCLE_STANDARD { "Standard", "Balanced clean for most gear",   180, 180,  60, 120, 28, 300 };
CycleProfile CYCLE_DEEP     { "Deep",     "Heavy saturation for deep clean", 300, 240, 120, 180, 72, 600 };

bool overrideLid          = DEFAULT_OVERRIDE_LID;
bool overrideFilter       = DEFAULT_OVERRIDE_FILTER;
bool overrideFanFault     = DEFAULT_OVERRIDE_FAN_FAULT;
bool overrideOzoneSafety  = DEFAULT_OVERRIDE_OZONE_SAFETY;
uint8_t uiBrightnessDuty  = BACKLIGHT_DUTY;
uint8_t defaultModeIndex  = 1;
uint32_t persistedClockStartMinutes = (19UL * 60UL) + 42UL;

static constexpr const char* kPrefsNs = "zeus";
static constexpr const char* kPrefBrightness = "bright";
static constexpr const char* kPrefDefaultMode = "defmode";
static constexpr const char* kPrefClockMinutes = "clockmin";

void load_persisted_settings() {
  Preferences prefs;
  if (!prefs.begin(kPrefsNs, true)) return;
  uiBrightnessDuty = prefs.getUChar(kPrefBrightness, BACKLIGHT_DUTY);
  defaultModeIndex = prefs.getUChar(kPrefDefaultMode, 1) % 3;
  persistedClockStartMinutes = prefs.getUInt(kPrefClockMinutes, persistedClockStartMinutes) % (24UL * 60UL);
  prefs.end();
}

void save_brightness_setting(uint8_t duty) {
  uiBrightnessDuty = duty;
  Preferences prefs;
  if (!prefs.begin(kPrefsNs, false)) return;
  prefs.putUChar(kPrefBrightness, duty);
  prefs.end();
}

void save_default_mode_setting(uint8_t mode_idx) {
  defaultModeIndex = mode_idx % 3;
  Preferences prefs;
  if (!prefs.begin(kPrefsNs, false)) return;
  prefs.putUChar(kPrefDefaultMode, defaultModeIndex);
  prefs.end();
}

void save_clock_setting(uint32_t total_minutes) {
  persistedClockStartMinutes = total_minutes % (24UL * 60UL);
  Preferences prefs;
  if (!prefs.begin(kPrefsNs, false)) return;
  prefs.putUInt(kPrefClockMinutes, persistedClockStartMinutes);
  prefs.end();
}

// ───────────────────────── Wi-Fi / phone storage ─────────────────────────
static constexpr const char* kNetNs        = "zeus_net";
static constexpr const char* kPrefWifiSsid = "ssid";
static constexpr const char* kPrefWifiPass = "pass";
static constexpr const char* kPrefPhone    = "phone";

bool load_wifi_credentials(char* ssid, size_t ssid_n, char* pass, size_t pass_n) {
  if (!ssid || !pass || ssid_n == 0 || pass_n == 0) return false;
  ssid[0] = 0; pass[0] = 0;
  Preferences prefs;
  if (!prefs.begin(kNetNs, true)) return false;
  size_t s = prefs.getString(kPrefWifiSsid, ssid, ssid_n);
  prefs.getString(kPrefWifiPass, pass, pass_n);
  prefs.end();
  return s > 0 && ssid[0] != 0;
}

bool load_phone_number(char* phone, size_t phone_n) {
  if (!phone || phone_n == 0) return false;
  phone[0] = 0;
  Preferences prefs;
  if (!prefs.begin(kNetNs, true)) return false;
  size_t s = prefs.getString(kPrefPhone, phone, phone_n);
  prefs.end();
  return s > 0 && phone[0] != 0;
}

void save_wifi_and_phone(const char* ssid, const char* pass, const char* phone) {
  Preferences prefs;
  if (!prefs.begin(kNetNs, false)) return;
  if (ssid)  prefs.putString(kPrefWifiSsid, ssid);
  if (pass)  prefs.putString(kPrefWifiPass, pass);
  if (phone) prefs.putString(kPrefPhone, phone);
  prefs.end();
}

void clear_wifi_and_phone() {
  Preferences prefs;
  if (!prefs.begin(kNetNs, false)) return;
  prefs.remove(kPrefWifiSsid);
  prefs.remove(kPrefWifiPass);
  prefs.remove(kPrefPhone);
  prefs.end();
}

bool has_saved_wifi() {
  Preferences prefs;
  if (!prefs.begin(kNetNs, true)) return false;
  bool ok = prefs.isKey(kPrefWifiSsid);
  prefs.end();
  return ok;
}
