#include <Arduino.h>
#include <driver/rmt.h>
#include <esp_err.h>
#include "status_led.h"

#ifndef STATUS_LED_PIN
#define STATUS_LED_PIN 18
#endif
#ifndef STATUS_LED_BRIGHTNESS
#define STATUS_LED_BRIGHTNESS 40
#endif
#ifndef STATUS_LED_GRBW
#define STATUS_LED_GRBW 1
#endif

static_assert(STATUS_LED_BRIGHTNESS >= 1 && STATUS_LED_BRIGHTNESS <= 255,
              "STATUS_LED_BRIGHTNESS must be in the range 1..255");
static_assert(STATUS_LED_GRBW == 0 || STATUS_LED_GRBW == 1,
              "STATUS_LED_GRBW must be 0 (RGBW) or 1 (GRBW)");

namespace statusled {
namespace {
constexpr rmt_channel_t kChannel = RMT_CHANNEL_0;
constexpr uint8_t kBrightness = STATUS_LED_BRIGHTNESS;
constexpr size_t kItemCount = 33;  // 32 RGBW bits + 100 us reset/latch.
// Static storage: the IDF RMT driver may read the items until TX is complete.
rmt_item32_t items[kItemCount]{};
bool available = false;
bool inFlight = false;
bool haveColor = false;
Color lastColor = Color::Off;

void encode(Color color) {
  const uint8_t red = color == Color::Red ? kBrightness : 0;
  const uint8_t blue = color == Color::Blue ? kBrightness : 0;
  // White is deliberately off. SK6812-compatible RGBW pixels usually use GRBW.
  const uint8_t bytes[4] = {STATUS_LED_GRBW ? uint8_t(0) : red,
                            STATUS_LED_GRBW ? red : uint8_t(0), blue, 0};
  size_t index = 0;
  for (uint8_t value : bytes) {
    for (int bit = 7; bit >= 0; --bit) {
      const bool one = (value & (1u << bit)) != 0;
      auto& item = items[index++];
      item.level0 = 1;
      item.duration0 = one ? 6 : 3;  // 0.6 us or 0.3 us high (100 ns ticks)
      item.level1 = 0;
      item.duration1 = one ? 6 : 9;  // 0.6 us or 0.9 us low
    }
  }
  items[32].level0 = 0;
  items[32].duration0 = 500;
  items[32].level1 = 0;
  items[32].duration1 = 500;  // 100 us low (latch/reset)
}
}  // namespace

bool begin() {
  rmt_config_t config = RMT_DEFAULT_CONFIG_TX(static_cast<gpio_num_t>(STATUS_LED_PIN), kChannel);
  config.clk_div = 8;  // 80 MHz APB -> 10 MHz -> 100 ns per tick.
  esp_err_t error = rmt_config(&config);
  if (error == ESP_OK) error = rmt_set_source_clk(kChannel, RMT_BASECLK_APB);
  if (error == ESP_OK) error = rmt_driver_install(kChannel, 0, 0);
  if (error != ESP_OK) {
    Serial.printf("[LED] RMT initialization failed: %s\n", esp_err_to_name(error));
    return false;
  }
  available = true;
  Serial.printf("[LED] RGBW status pixel on GPIO%d (%s, brightness %u)\n",
                STATUS_LED_PIN, STATUS_LED_GRBW ? "GRBW" : "RGBW",
                static_cast<unsigned>(kBrightness));
  return true;
}

void show(Color color) {
  if (!available || (haveColor && color == lastColor)) return;
  if (inFlight) {
    // Poll without blocking and do not overwrite a frame still in use.
    const esp_err_t result = rmt_wait_tx_done(kChannel, 0);
    if (result == ESP_ERR_TIMEOUT) return;
    if (result != ESP_OK) {
      available = false;
      Serial.printf("[LED] RMT wait failed: %s\n", esp_err_to_name(result));
      return;
    }
    inFlight = false;
  }
  encode(color);
  const esp_err_t result = rmt_write_items(kChannel, items, kItemCount, false);
  if (result != ESP_OK) {
    available = false;
    Serial.printf("[LED] RMT transmission failed: %s\n", esp_err_to_name(result));
    return;
  }
  lastColor = color;
  haveColor = true;
  inFlight = true;
}
}  // namespace statusled
