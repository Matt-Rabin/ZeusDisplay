// Wi-Fi provisioning + station-mode helper.
// SoftAP "Zeus-Setup" + captive portal -> form post -> save NVS + connect to STA.
#pragma once
#include <Arduino.h>

namespace zeus::net {

enum class ProvisionState : uint8_t {
  Idle,            // not provisioning; STA may or may not be connected
  PortalActive,    // SoftAP up, waiting for form submission
  Connecting,      // tearing down AP, attempting STA connect with submitted creds
  Succeeded,       // STA connected, creds saved; transient — UI consumes and clears
  Failed,          // last attempt failed; portal may still be up for retry
};

void begin();        // boot: load saved creds, kick off STA reconnect (non-blocking)
void tick();         // call from main loop — drives state machine, DNS, timeouts

void start_provisioning();   // tear down STA, bring up SoftAP + captive portal
void cancel_provisioning();  // user-initiated cancel: tear down AP, return to STA-saved
void forget_credentials();   // wipe NVS, drop STA, do NOT auto-launch portal

ProvisionState state();
bool is_sta_connected();
const char* current_ssid();          // STA SSID if connected, else ""
uint32_t portal_remaining_ms();      // 0 when not provisioning
const char* last_error();            // human-readable last failure (empty if none)

// Wi-Fi Network Config QR-code payload for the provisioning AP.
// Format per the de-facto standard: WIFI:T:nopass;S:<ssid>;;
const char* softap_qr_payload();

// UI handshake: returns true and clears once when a Succeeded/Failed state is consumed.
bool consume_succeeded();
bool consume_failed();

} // namespace zeus::net
