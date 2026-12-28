#pragma once

#include "status_led_pattern.h"

namespace statusled {
// GPIO18, one SK6812-compatible RGBW pixel. Returns false on RMT setup failure.
// Failure is non-fatal: the Carrera bridge continues to work without its LED.
bool begin();
// Sends only if the requested color changes; RMT transmits asynchronously.
// Must be called from the Arduino setup/loop task, not a BLE callback.
void show(Color color);
}  // namespace statusled
