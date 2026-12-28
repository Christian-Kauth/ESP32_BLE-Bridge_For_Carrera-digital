#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "status_led_pattern.h"

using statusled::Color;
using statusled::Pattern;

int main() {
  Pattern p;
  // No valid firmware always takes precedence, even if a BLE client connects.
  assert(p.update(0, false, false, false) == Color::Red);
  assert(p.update(499, false, true, true) == Color::Red);
  p.noteActivity(500);
  assert(p.update(500, false, true, true) == Color::Off);
  assert(p.update(1000, false, true, true) == Color::Red);

  // Firmware is valid but BLE hasn't confirmed advertising yet.
  assert(p.update(1001, true, false, false) == Color::Off);
  assert(p.update(1010, true, true, false) == Color::Blue);
  assert(p.update(1509, true, true, false) == Color::Blue);
  assert(p.update(1510, true, true, false) == Color::Off);

  // Connection is solid blue when idle.
  p.clearActivity();
  assert(p.update(1520, true, false, true) == Color::Blue);
  assert(p.update(2020, true, false, true) == Color::Blue);

  // A single packet gives a visible burst; continuous polling must not reset it.
  p.noteActivity(2030);
  assert(p.update(2030, true, false, true) == Color::Blue);
  p.noteActivity(2050);
  p.noteActivity(2090);
  assert(p.update(2105, true, false, true) == Color::Off);
  p.noteActivity(2110);
  assert(p.update(2180, true, false, true) == Color::Blue);
  assert(p.update(2255, true, false, true) == Color::Off);
  assert(p.update(2409, true, false, true) == Color::Off);
  assert(p.update(2410, true, false, true) == Color::Blue);
  assert(p.update(3000, true, false, true) == Color::Blue);

  // A new connection does not inherit the previous client's activity.
  p.noteActivity(3010);
  p.clearActivity();
  assert(p.update(3020, true, false, false) == Color::Off);
  assert(p.update(3500, true, true, false) == Color::Blue);
  assert(p.update(4000, true, true, false) == Color::Off);

  // millis() wraps after ~49.7 days. Unsigned subtraction keeps the phase.
  Pattern wrap;
  assert(wrap.update(UINT32_MAX - 100, true, false, true) == Color::Blue);
  wrap.noteActivity(UINT32_MAX - 50);
  assert(wrap.update(UINT32_MAX - 50, true, false, true) == Color::Blue);
  assert(wrap.update(24, true, false, true) == Color::Off);
  assert(wrap.update(99, true, false, true) == Color::Blue);
  assert(wrap.update(249, true, false, true) == Color::Blue);
  assert(wrap.update(1000, true, false, true) == Color::Blue);

  puts("All RGBW status pattern tests passed.");
}
