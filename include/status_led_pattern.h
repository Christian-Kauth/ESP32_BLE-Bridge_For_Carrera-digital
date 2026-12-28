#pragma once

#include <stdint.h>

namespace statusled {

enum class Color : uint8_t { Off, Red, Blue };
enum class Mode : uint8_t { Unset, Off, NoFirmware, Advertising, Connected, Activity };

// Status indication is independent of the UART and BLE state machines.
// This pure C++ part is also tested on the host without an ESP32.
class Pattern {
 public:
  static constexpr uint32_t kSlowHalfPeriodMs = 500;
  static constexpr uint32_t kFastHalfPeriodMs = 75;
  static constexpr uint32_t kActivityHoldMs = 150;

  void noteActivity(uint32_t now) {
    haveActivity_ = true;
    lastActivity_ = now;
  }

  void clearActivity() { haveActivity_ = false; }

  Color update(uint32_t now, bool firmwareValid, bool advertisingReady, bool connected) {
    if (haveActivity_ && now - lastActivity_ >= kActivityHoldMs) haveActivity_ = false;

    Mode next = Mode::Off;
    if (!firmwareValid) next = Mode::NoFirmware;
    else if (connected) next = haveActivity_ ? Mode::Activity : Mode::Connected;
    else if (advertisingReady) next = Mode::Advertising;

    // Restart the blink phase only on a change of state, not on each packet.
    // Continuous polling therefore produces a visible fast blink.
    if (next != mode_) {
      mode_ = next;
      modeSince_ = now;
    }
    const uint32_t elapsed = now - modeSince_;
    switch (mode_) {
      case Mode::NoFirmware:
        return (elapsed / kSlowHalfPeriodMs) % 2 == 0 ? Color::Red : Color::Off;
      case Mode::Advertising:
        return (elapsed / kSlowHalfPeriodMs) % 2 == 0 ? Color::Blue : Color::Off;
      case Mode::Connected:
        return Color::Blue;
      case Mode::Activity:
        return (elapsed / kFastHalfPeriodMs) % 2 == 0 ? Color::Blue : Color::Off;
      default:
        return Color::Off;
    }
  }

 private:
  Mode mode_ = Mode::Unset;
  uint32_t modeSince_ = 0;
  uint32_t lastActivity_ = 0;
  bool haveActivity_ = false;
};

}  // namespace statusled
