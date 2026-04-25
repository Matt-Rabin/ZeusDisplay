#include "wifi_provision.h"
#include "portal.h"
#include "config.h"

#include <WiFi.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <esp_wifi.h>

namespace zeus::net {

namespace {

constexpr uint32_t CONNECT_ATTEMPT_TIMEOUT_MS = 20UL * 1000UL;
constexpr uint16_t DNS_PORT  = 53;
constexpr uint16_t HTTP_PORT = 80;

ProvisionState g_state = ProvisionState::Idle;

AsyncWebServer* g_server = nullptr;
DNSServer*      g_dns    = nullptr;
bool            g_ap_active = false;

uint32_t g_portal_started_ms = 0;
uint32_t g_connect_started_ms = 0;
char     g_last_error[64] = {0};

// Pending submission, populated by /save handler, consumed by tick().
struct Pending {
  bool armed = false;
  char ssid[WIFI_SSID_MAX_LEN];
  char pass[WIFI_PASS_MAX_LEN];
  char phone[PHONE_MAX_LEN];
};
Pending g_pending;

// Cache of last scan, formatted as <option> entries.
String   g_scan_options;
bool     g_event_handler_registered = false;
int      g_last_disconnect_reason   = 0;

// UI consumption flags.
bool g_succeeded_pending_ui = false;
bool g_failed_pending_ui    = false;

String html_escape(const String& in) {
  String out; out.reserve(in.length() + 8);
  for (size_t i = 0; i < in.length(); ++i) {
    char c = in[i];
    switch (c) {
      case '&':  out += "&amp;";  break;
      case '<':  out += "&lt;";   break;
      case '>':  out += "&gt;";   break;
      case '"':  out += "&quot;"; break;
      case '\'': out += "&#39;";  break;
      default:   out += c;        break;
    }
  }
  return out;
}

void rebuild_scan_options(int8_t found) {
  String opts;
  if (found <= 0) {
    opts = F("<option value=\"\" disabled selected>No networks found</option>");
  } else {
    for (int i = 0; i < found; ++i) {
      String ssid = WiFi.SSID(i);
      if (ssid.length() == 0) continue;
      int rssi = WiFi.RSSI(i);
      String esc = html_escape(ssid);
      opts += "<option value=\"" + esc + "\">" + esc + "  (" + String(rssi) + " dBm)</option>";
    }
  }
  g_scan_options = opts;
  WiFi.scanDelete();
}

void register_wifi_events_once() {
  if (g_event_handler_registered) return;
  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info){
    switch (event) {
      case ARDUINO_EVENT_WIFI_AP_START:
        Serial.printf("[wifi-evt] AP_START  mode=%d ip=%s\n",
                      WiFi.getMode(), WiFi.softAPIP().toString().c_str());
        break;
      case ARDUINO_EVENT_WIFI_AP_STOP:
        Serial.println("[wifi-evt] AP_STOP");
        break;
      case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
        Serial.println("[wifi-evt] AP_STACONNECTED (a phone joined)");
        break;
      case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
        Serial.println("[wifi-evt] AP_STADISCONNECTED");
        break;
      case ARDUINO_EVENT_WIFI_STA_START:
        Serial.printf("[wifi-evt] STA_START mode=%d\n", WiFi.getMode());
        break;
      case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        Serial.println("[wifi-evt] STA_CONNECTED");
        break;
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        g_last_disconnect_reason = info.wifi_sta_disconnected.reason;
        Serial.printf("[wifi-evt] STA_DISCONNECTED reason=%d\n",
                      info.wifi_sta_disconnected.reason);
        break;
      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        Serial.printf("[wifi-evt] STA_GOT_IP ip=%s\n",
                      IPAddress(info.got_ip.ip_info.ip.addr).toString().c_str());
        break;
      case ARDUINO_EVENT_WIFI_SCAN_DONE:
        Serial.printf("[wifi-evt] SCAN_DONE found=%u\n",
                      (unsigned)info.wifi_scan_done.number);
        break;
      default:
        Serial.printf("[wifi-evt] event=%d\n", (int)event);
        break;
    }
  });
  g_event_handler_registered = true;
}

String render_portal(const String& error_html) {
  String out = PORTAL_HTML;
  String nets = g_scan_options.length() ? g_scan_options
                                        : String(F("<option value=\"\" disabled selected>Scanning...</option>"));
  out.replace("{{NETWORKS}}", nets);
  if (error_html.length()) {
    out.replace("{{ERROR}}", "<div class=\"err\">" + html_escape(error_html) + "</div>");
  } else {
    out.replace("{{ERROR}}", "");
  }
  return out;
}

void send_portal(AsyncWebServerRequest* req, const String& err = "") {
  AsyncWebServerResponse* resp = req->beginResponse(200, "text/html; charset=utf-8", render_portal(err));
  resp->addHeader("Cache-Control", "no-store");
  req->send(resp);
}

void send_connecting_page(AsyncWebServerRequest* req) {
  static const char* PAGE =
    "<!doctype html><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Zeus &middot; Connecting</title>"
    "<style>body{background:#000;color:#fff;font-family:-apple-system,sans-serif;"
    "text-align:center;padding:60px 20px;}h1{color:#6BC8E9;letter-spacing:8px;}p{color:#9aa1a3;}</style>"
    "<h1>Z E U S</h1><p>Connecting to your network...<br>You can close this page.</p>";
  AsyncWebServerResponse* resp = req->beginResponse(200, "text/html; charset=utf-8", PAGE);
  resp->addHeader("Cache-Control", "no-store");
  req->send(resp);
}

void redirect_to_root(AsyncWebServerRequest* req) {
  // Send a 302 to the AP IP root. Using the soft-AP IP keeps captive portal detectors happy.
  IPAddress ip = WiFi.softAPIP();
  String loc  = String("http://") + ip.toString() + "/";
  AsyncWebServerResponse* resp = req->beginResponse(302, "text/plain", "redirecting");
  resp->addHeader("Location", loc);
  resp->addHeader("Cache-Control", "no-store");
  req->send(resp);
}

void handle_save(AsyncWebServerRequest* req) {
  if (!req->hasParam("ssid", true) || !req->hasParam("phone", true)) {
    send_portal(req, "Missing SSID or phone number.");
    return;
  }
  String ssid  = req->getParam("ssid", true)->value();
  String pass  = req->hasParam("pass", true) ? req->getParam("pass", true)->value() : String("");
  String phone = req->getParam("phone", true)->value();

  ssid.trim(); phone.trim();
  if (ssid.length() == 0 || ssid.length() >= WIFI_SSID_MAX_LEN) {
    send_portal(req, "Network name is empty or too long.");
    return;
  }
  if (pass.length() >= WIFI_PASS_MAX_LEN) {
    send_portal(req, "Password is too long.");
    return;
  }
  if (phone.length() == 0 || phone.length() >= PHONE_MAX_LEN) {
    send_portal(req, "Phone number is empty or too long.");
    return;
  }

  // Stage the submission for the main loop. The async handler MUST NOT call WiFi.begin
  // — that would tear down the TCP stack while we're still inside the response callback.
  strncpy(g_pending.ssid,  ssid.c_str(),  sizeof(g_pending.ssid));   g_pending.ssid[sizeof(g_pending.ssid)-1] = 0;
  strncpy(g_pending.pass,  pass.c_str(),  sizeof(g_pending.pass));   g_pending.pass[sizeof(g_pending.pass)-1] = 0;
  strncpy(g_pending.phone, phone.c_str(), sizeof(g_pending.phone));  g_pending.phone[sizeof(g_pending.phone)-1] = 0;
  g_pending.armed = true;

  send_connecting_page(req);
}

void install_routes() {
  if (!g_server) return;

  g_server->on("/", HTTP_GET, [](AsyncWebServerRequest* r){ send_portal(r); });
  g_server->on("/save", HTTP_POST, handle_save);

  // Captive-portal probe URLs that vendors use to detect a captive network.
  // Returning a redirect (or non-204 response) prompts the OS to launch the portal.
  auto probe_redirect = [](AsyncWebServerRequest* r){ redirect_to_root(r); };
  g_server->on("/generate_204",        HTTP_GET, probe_redirect);  // Android
  g_server->on("/gen_204",             HTTP_GET, probe_redirect);
  g_server->on("/hotspot-detect.html", HTTP_GET, probe_redirect);  // Apple
  g_server->on("/library/test/success.html", HTTP_GET, probe_redirect); // Apple
  g_server->on("/connecttest.txt",     HTTP_GET, probe_redirect);  // Windows
  g_server->on("/redirect",            HTTP_GET, probe_redirect);  // Windows
  g_server->on("/ncsi.txt",            HTTP_GET, probe_redirect);  // Windows
  g_server->on("/canonical.html",      HTTP_GET, probe_redirect);  // Ubuntu
  g_server->on("/success.txt",         HTTP_GET, probe_redirect);  // Firefox

  g_server->onNotFound(probe_redirect);
}

void teardown_ap() {
  if (g_server) { g_server->end(); delete g_server; g_server = nullptr; }
  if (g_dns)    { g_dns->stop();    delete g_dns;    g_dns    = nullptr; }
  if (g_ap_active) {
    WiFi.softAPdisconnect(true);
    g_ap_active = false;
  }
  g_scan_options = "";
}

void bring_up_ap() {
  register_wifi_events_once();
  WiFi.persistent(false);
  WiFi.disconnect(true, false);

  // Phase 1 — scan in STA-only so the AP doesn't fight the radio. With AP+STA
  // active during a scan, the radio channel-hops and the AP barely beacons,
  // which is the usual "AP up but invisible to phones" symptom.
  WiFi.mode(WIFI_OFF);
  delay(120);
  WiFi.mode(WIFI_STA);
  delay(120);
  Serial.printf("[wifi] scanning (mode=%d)...\n", WiFi.getMode());
  int n = WiFi.scanNetworks(/*async*/false, /*show_hidden*/true);
  Serial.printf("[wifi] scan returned %d\n", n);
  rebuild_scan_options(n);

  // Phase 2 — switch to AP-only for stable, dedicated beaconing.
  WiFi.mode(WIFI_OFF);
  delay(120);
  WiFi.mode(WIFI_AP);
  delay(120);
  WiFi.setSleep(false);  // belt-and-suspenders: ensure no power-save in AP mode

  IPAddress ap_ip(192,168,4,1);
  IPAddress ap_gw(192,168,4,1);
  IPAddress ap_mask(255,255,255,0);

  bool cfg_ok = WiFi.softAPConfig(ap_ip, ap_gw, ap_mask);
  // Open AP, channel 1, not hidden, max 4 clients.
  bool ap_ok = WiFi.softAP(SOFTAP_SSID, /*pass*/nullptr, /*ch*/1, /*hidden*/0, /*max*/4);
  delay(200);

  Serial.printf("[wifi] AP up cfg=%d softAP=%d mode=%d ssid='%s' ip=%s mac=%s\n",
                cfg_ok, ap_ok, WiFi.getMode(), SOFTAP_SSID,
                WiFi.softAPIP().toString().c_str(),
                WiFi.softAPmacAddress().c_str());
  g_ap_active = ap_ok;

  if (!g_dns) {
    g_dns = new DNSServer();
    g_dns->setErrorReplyCode(DNSReplyCode::NoError);
    g_dns->start(DNS_PORT, "*", ap_ip);
  }
  if (!g_server) {
    g_server = new AsyncWebServer(HTTP_PORT);
    install_routes();
    g_server->begin();
  }
}

void try_connect_with_pending() {
  // Bring STA up alongside the AP so the portal stays reachable while we connect.
  WiFi.mode(WIFI_AP_STA);
  delay(50);
  g_last_disconnect_reason = 0;
  WiFi.begin(g_pending.ssid, g_pending.pass);
  g_connect_started_ms = millis();
  g_state = ProvisionState::Connecting;
  g_last_error[0] = 0;
  Serial.printf("[wifi] connecting to '%s' (mode=%d)\n", g_pending.ssid, WiFi.getMode());
}

// Map ESP-IDF disconnect reasons to human-readable strings.
// See enum wifi_err_reason_t in esp_wifi_types.h.
const char* friendly_reason(int reason) {
  switch (reason) {
    case 15:  return "Wrong password.";                  // 4WAY_HANDSHAKE_TIMEOUT
    case 2:                                              // AUTH_EXPIRE
    case 6:   return "Auth expired — try again.";        // NOT_AUTHED
    case 200: return "Auth failed — wrong password?";    // AUTH_FAIL
    case 201: return "Network not found.";               // NO_AP_FOUND
    case 202: return "Wrong password.";                  // ASSOC_FAIL
    case 203: return "Handshake timed out.";             // HANDSHAKE_TIMEOUT
    case 8:   return "Disconnected by router.";          // ASSOC_LEAVE
    case 0:   return "Couldn't connect.";
    default:  return "Couldn't connect — check your password.";
  }
}

void on_connect_success() {
  save_wifi_and_phone(g_pending.ssid, g_pending.pass, g_pending.phone);
  Serial.printf("[wifi] connected, IP=%s\n", WiFi.localIP().toString().c_str());
  teardown_ap();
  // Drop AP entirely and stay in STA.
  WiFi.mode(WIFI_STA);
  g_pending.armed = false;
  g_state = ProvisionState::Succeeded;
  g_succeeded_pending_ui = true;
}

void on_connect_failure(const char* why) {
  strncpy(g_last_error, why ? why : "unknown", sizeof(g_last_error)-1);
  g_last_error[sizeof(g_last_error)-1] = 0;
  Serial.printf("[wifi] connect failed: %s\n", g_last_error);
  // Clear pending creds so the form must be resubmitted; keep AP+portal up.
  g_pending.armed = false;
  // Drop STA but keep AP beaconing on a stable channel for retry.
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_AP);
  g_state = ProvisionState::PortalActive;
  g_failed_pending_ui = true;
}

} // namespace

void begin() {
  WiFi.persistent(false);
  char ssid[WIFI_SSID_MAX_LEN], pass[WIFI_PASS_MAX_LEN];
  if (load_wifi_credentials(ssid, sizeof(ssid), pass, sizeof(pass))) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, pass);
    Serial.printf("[wifi] auto-connecting to '%s'\n", ssid);
  } else {
    WiFi.mode(WIFI_OFF);
  }
  g_state = ProvisionState::Idle;
}

void tick() {
  if (g_dns) g_dns->processNextRequest();

  switch (g_state) {
    case ProvisionState::PortalActive: {
      if (g_pending.armed) { try_connect_with_pending(); break; }
      // Periodic AP-status heartbeat for diagnostics — once every 5 s.
      static uint32_t s_last_hb = 0;
      if (millis() - s_last_hb >= 5000) {
        s_last_hb = millis();
        Serial.printf("[wifi] portal heartbeat: mode=%d ap_clients=%u remaining=%us\n",
                      WiFi.getMode(),
                      (unsigned)WiFi.softAPgetStationNum(),
                      (unsigned)((PROVISION_TIMEOUT_MS - (millis() - g_portal_started_ms))/1000));
      }
      if (millis() - g_portal_started_ms >= PROVISION_TIMEOUT_MS) {
        Serial.println("[wifi] provisioning timed out");
        teardown_ap();
        // Restore previous saved STA if any.
        char ssid[WIFI_SSID_MAX_LEN], pass[WIFI_PASS_MAX_LEN];
        if (load_wifi_credentials(ssid, sizeof(ssid), pass, sizeof(pass))) {
          WiFi.mode(WIFI_STA);
          WiFi.begin(ssid, pass);
        } else {
          WiFi.mode(WIFI_OFF);
        }
        strncpy(g_last_error, "Setup timed out.", sizeof(g_last_error)-1);
        g_failed_pending_ui = true;
        g_state = ProvisionState::Idle;
      }
      break;
    }
    case ProvisionState::Connecting: {
      wl_status_t s = WiFi.status();
      if (s == WL_CONNECTED) { on_connect_success(); break; }
      if (millis() - g_connect_started_ms >= CONNECT_ATTEMPT_TIMEOUT_MS) {
        on_connect_failure(friendly_reason(g_last_disconnect_reason));
        break;
      }
      // some failure codes appear quickly
      if (s == WL_CONNECT_FAILED || s == WL_NO_SSID_AVAIL) {
        on_connect_failure(s == WL_NO_SSID_AVAIL ? "Network not found."
                                                 : friendly_reason(g_last_disconnect_reason));
        break;
      }
      break;
    }
    case ProvisionState::Idle:
    case ProvisionState::Succeeded:
    case ProvisionState::Failed:
      break;
  }
}

void start_provisioning() {
  if (g_state == ProvisionState::PortalActive || g_state == ProvisionState::Connecting) return;
  bring_up_ap();
  g_portal_started_ms = millis();
  g_pending.armed = false;
  g_last_error[0] = 0;
  g_state = ProvisionState::PortalActive;
  Serial.printf("[wifi] portal up: SSID '%s', http://%s/\n",
                SOFTAP_SSID, WiFi.softAPIP().toString().c_str());
}

void cancel_provisioning() {
  if (g_state != ProvisionState::PortalActive && g_state != ProvisionState::Connecting) return;
  teardown_ap();
  char ssid[WIFI_SSID_MAX_LEN], pass[WIFI_PASS_MAX_LEN];
  if (load_wifi_credentials(ssid, sizeof(ssid), pass, sizeof(pass))) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, pass);
  } else {
    WiFi.mode(WIFI_OFF);
  }
  g_state = ProvisionState::Idle;
}

void forget_credentials() {
  clear_wifi_and_phone();
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  g_state = ProvisionState::Idle;
}

ProvisionState state() { return g_state; }

bool is_sta_connected() { return WiFi.isConnected(); }

const char* current_ssid() {
  static String s;
  s = WiFi.isConnected() ? WiFi.SSID() : String("");
  return s.c_str();
}

uint32_t portal_remaining_ms() {
  if (g_state != ProvisionState::PortalActive) return 0;
  uint32_t e = millis() - g_portal_started_ms;
  return (e >= PROVISION_TIMEOUT_MS) ? 0 : (PROVISION_TIMEOUT_MS - e);
}

const char* last_error() { return g_last_error; }

bool consume_succeeded() { bool v = g_succeeded_pending_ui; g_succeeded_pending_ui = false; return v; }
bool consume_failed()    { bool v = g_failed_pending_ui;    g_failed_pending_ui    = false; return v; }

const char* softap_qr_payload() {
  // Static so the c_str() outlives the call.
  static String s;
  s = String("WIFI:T:nopass;S:") + SOFTAP_SSID + ";;";
  return s.c_str();
}

} // namespace zeus::net
