#include "twilio.h"
#include "wifi_provision.h"
#include "config.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <base64.h>

namespace zeus::net::twilio {

namespace {

constexpr size_t BODY_MAX_LEN = 160;

struct Pending {
  bool armed = false;
  char body[BODY_MAX_LEN];
};
Pending g_pending;

String url_encode(const String& s) {
  String out; out.reserve(s.length() * 3);
  static const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < s.length(); ++i) {
    char c = s[i];
    bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
    if (unreserved) out += c;
    else { out += '%'; out += hex[(c >> 4) & 0xF]; out += hex[c & 0xF]; }
  }
  return out;
}

void perform_post() {
  char to[PHONE_MAX_LEN];
  if (!load_phone_number(to, sizeof(to))) {
    Serial.println("[twilio] no phone number; skip");
    return;
  }
  if (!WiFi.isConnected()) {
    Serial.println("[twilio] no Wi-Fi; skip");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();   // Twilio uses CA-signed certs; for production, pin the cert.

  HTTPClient http;
  String url = String("https://api.twilio.com/2010-04-01/Accounts/")
             + TWILIO_ACCOUNT_SID + "/Messages.json";
  if (!http.begin(client, url)) {
    Serial.println("[twilio] http.begin failed");
    return;
  }
  http.setTimeout(8000);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.setAuthorization(TWILIO_ACCOUNT_SID, TWILIO_AUTH_TOKEN);

  String form;
  form  = "To="   + url_encode(to);
  form += "&From="+ url_encode(TWILIO_FROM_NUMBER);
  form += "&Body="+ url_encode(g_pending.body);

  int code = http.POST(form);
  if (code > 0) {
    Serial.printf("[twilio] POST -> %d\n", code);
    if (code >= 400) {
      String resp = http.getString();
      Serial.printf("[twilio] err body: %s\n", resp.c_str());
    }
  } else {
    Serial.printf("[twilio] POST failed: %s\n", http.errorToString(code).c_str());
  }
  http.end();
}

} // namespace

void begin() { g_pending.armed = false; }

bool queue(const char* body) {
  if (!body) return false;
  // No point queueing if we'll never be able to send.
  if (!has_saved_wifi()) return false;
  char phone[PHONE_MAX_LEN];
  if (!load_phone_number(phone, sizeof(phone))) return false;
  strncpy(g_pending.body, body, sizeof(g_pending.body));
  g_pending.body[sizeof(g_pending.body)-1] = 0;
  g_pending.armed = true;
  return true;
}

void notify_cycle_complete() { queue(TWILIO_CYCLE_DONE_BODY); }

void tick() {
  if (!g_pending.armed) return;
  if (!WiFi.isConnected()) return;     // wait until link is up; fail silently if it never returns
  if (zeus::net::state() == zeus::net::ProvisionState::PortalActive ||
      zeus::net::state() == zeus::net::ProvisionState::Connecting) {
    return;                            // don't fight the provisioner for the radio
  }
  // Disarm before the network call so a slow POST can't be retried twice
  // if tick() races; failures here are intentionally silent.
  g_pending.armed = false;
  perform_post();
}

} // namespace zeus::net::twilio
