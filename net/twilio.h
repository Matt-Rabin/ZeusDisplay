// Twilio SMS sender. Queues a message from the cycle event handler;
// the actual HTTPS POST happens in tick() from the main loop, never inside
// an async web server handler (HTTPClient + AsyncTCP can deadlock the LWIP
// stack on ESP32-S3 if invoked from within a request callback).
#pragma once
#include <Arduino.h>

namespace zeus::net::twilio {

void begin();
void tick();

// Queue an SMS to the saved number with the supplied body. No-op (returns false)
// if there's nothing to send (no number / no Wi-Fi). The send itself is async.
bool queue(const char* body);

// Convenience for the cycle-completion event.
void notify_cycle_complete();

} // namespace zeus::net::twilio
