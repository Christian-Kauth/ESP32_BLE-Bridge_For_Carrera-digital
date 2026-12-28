#include <Arduino.h>
#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <atomic>
#include <esp_gap_ble_api.h>
#include <esp_bt_main.h>
#include <esp_err.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "bridge_protocol.h"
#include "status_led.h"

#ifndef CARRERA_RX_PIN
#define CARRERA_RX_PIN 25
#endif
#ifndef CARRERA_TX_PIN
#define CARRERA_TX_PIN 26
#endif
#ifndef BRIDGE_VERBOSE_POLL
#define BRIDGE_VERBOSE_POLL 0
#endif

namespace {
constexpr char kName[] = "Control_Unit";
// Carrera-compatible GATT interface expected by RaceHubOS (not an official adapter).
constexpr char kServiceUuid[] = "39df7777-b1b4-b90b-57f1-7144ae4e4a6a";
constexpr char kOutputUuid[]  = "39df8888-b1b4-b90b-57f1-7144ae4e4a6a";
constexpr char kNotifyUuid[]  = "39df9999-b1b4-b90b-57f1-7144ae4e4a6a";
constexpr uint32_t kCuBaud = 19200;
constexpr uint32_t kResponseTimeoutMs = 1200;
constexpr uint32_t kAdvertisingRestartMs = 500;
constexpr uint32_t kGapTimeoutMs = 2500;

struct QueuedCommand {
  carrera::Message message;
  uint32_t epoch;
};

QueueHandle_t commands = nullptr;
BLECharacteristic* notification = nullptr;
esp_ble_adv_params_t advertisingParams{};
bool advertisingConfigured = false;
// The request's return value alone is not proof of over-the-air advertising.
// Track the actual asynchronous GAP completion events.
std::atomic<int> advDataStatus{-1};
std::atomic<int> scanResponseStatus{-1};
std::atomic<int> advStartStatus{-1};
std::atomic<bool> connected{false};
std::atomic<uint32_t> connectionEpoch{0};
std::atomic<unsigned> rejectedCommands{0};
std::atomic<unsigned> overflowCommands{0};
carrera::Decoder decoder;
uint32_t activeEpoch = 0;
uint32_t sentAt = 0;
uint32_t restartAt = 0;
uint8_t expected = 0;
bool waiting = false;
bool restartAdvertising = false;
// LED state is owned by the Arduino task. BLE callbacks only update the
// existing atomic connection state; the LED never writes from a callback.
bool firmwareValid = false;
bool advertisingReady = false;
statusled::Pattern ledPattern;

void updateStatusLed() {
  statusled::show(ledPattern.update(millis(), firmwareValid, advertisingReady, connected.load()));
}

void printBytes(const char* label, const uint8_t* bytes, size_t length) {
  Serial.print(label);
  for (size_t i = 0; i < length; ++i) {
    Serial.write(bytes[i]);
  }
  Serial.println();
}

void clearUartInput() {
  while (Serial2.available()) Serial2.read();
  decoder.reset();
}

bool sendUart(const carrera::Message& command) {
  uint8_t frame[carrera::kMaxBody + 2];
  const size_t size = carrera::encodeRequest(command, frame);
  if (!size) return false;
  if (BRIDGE_VERBOSE_POLL || command.bytes[0] != '?') {
    printBytes("[CU TX] ", frame, size);
  }
  return Serial2.write(frame, size) == size;
}

// Read-only standalone firmware check. No racing or configuration commands
// are issued automatically, even if the BLE client is not connected.
void probeFirmware() {
  firmwareValid = false;
  updateStatusLed();
  clearUartInput();
  carrera::Message cmd{};
  cmd.bytes[0] = '0';
  cmd.size = 1;
  if (!sendUart(cmd)) {
    Serial.println("[CU] Cannot send firmware query.");
    return;
  }
  carrera::Message reply;
  unsigned received = 0;
  const uint32_t started = millis();
  while (millis() - started < kResponseTimeoutMs) {
    while (Serial2.available()) {
      const int byte = Serial2.read();
      if (byte < 0) break;
      ++received;
      if (decoder.feed(static_cast<uint8_t>(byte), reply) && carrera::validReply(reply, '0')) {
        firmwareValid = true;
        Serial.printf("[CU] Firmware: %c%c%c%c (UART OK)\n",
                      reply.bytes[1], reply.bytes[2], reply.bytes[3], reply.bytes[4]);
        updateStatusLed();
        return;
      }
    }
    updateStatusLed();
    delay(1);
  }
  Serial.printf("[CU] No valid firmware reply; RX bytes: %u. Check RX/TX, GND, levels, power.\n", received);
}

class ServerEvents final : public BLEServerCallbacks {
  void onConnect(BLEServer*) override {
    connectionEpoch.fetch_add(1);
    connected.store(true);
  }

  void onDisconnect(BLEServer*) override {
    connected.store(false);
    connectionEpoch.fetch_add(1);
  }
};

class CommandEvents final : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) override {
    // BLE callbacks run on a different task. Do not talk to the CU or wait
    // for a reply here; move a bounded command into the UART worker queue.
    if (!connected.load()) return;
    const std::string value = characteristic->getValue();
    if (value.empty() || value.size() > carrera::kMaxBody) {
      rejectedCommands.fetch_add(1);
      return;
    }
    QueuedCommand item{};
    item.epoch = connectionEpoch.load();
    item.message.size = value.size();
    memcpy(item.message.bytes, value.data(), value.size());
    if (!carrera::validCommand(item.message)) {
      rejectedCommands.fetch_add(1);
      return;
    }
    if (xQueueSend(commands, &item, 0) != pdTRUE) overflowCommands.fetch_add(1);
  }
};

void gapEvent(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param) {
  switch (event) {
    case ESP_GAP_BLE_ADV_DATA_RAW_SET_COMPLETE_EVT:
      advDataStatus.store(static_cast<int>(param->adv_data_raw_cmpl.status));
      break;
    case ESP_GAP_BLE_SCAN_RSP_DATA_RAW_SET_COMPLETE_EVT:
      scanResponseStatus.store(static_cast<int>(param->scan_rsp_data_raw_cmpl.status));
      break;
    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
      advStartStatus.store(static_cast<int>(param->adv_start_cmpl.status));
      break;
    default:
      break;
  }
}

bool checkGapResult(const char* operation, esp_err_t queued, std::atomic<int>& result) {
  if (queued != ESP_OK) {
    Serial.printf("[BLE] %s request FAILED: %s (%d)\n", operation, esp_err_to_name(queued), static_cast<int>(queued));
    return false;
  }
  const uint32_t started = millis();
  while (result.load() < 0 && millis() - started < kGapTimeoutMs) {
    updateStatusLed();
    delay(2);
  }
  const int status = result.load();
  if (status != ESP_BT_STATUS_SUCCESS) {
    if (status < 0) Serial.printf("[BLE] %s completion TIMEOUT\n", operation);
    else Serial.printf("[BLE] %s completion FAILED, GAP status=%d\n", operation, status);
    return false;
  }
  Serial.printf("[BLE] %s confirmed (GAP status=0)\n", operation);
  return true;
}

bool configureAdvertising() {
  // Put the precise RaceHubOS name into the primary packet. The 128-bit
  // service UUID goes in its scan response (both cannot fit in 31 bytes).
  BLEAdvertisementData adv;
  adv.setFlags(0x06);
  adv.setName(kName);
  std::string payload = adv.getPayload();
  BLEAdvertisementData response;
  response.setCompleteServices(BLEUUID(kServiceUuid));
  std::string scanPayload = response.getPayload();

  // Raw GAP configuration is asynchronous: configure and positively confirm
  // both packets before asking the controller to start advertising.
  advDataStatus.store(-1);
  const esp_err_t advResult = esp_ble_gap_config_adv_data_raw(
      reinterpret_cast<uint8_t*>(&payload[0]), payload.size());
  if (!checkGapResult("Advertising payload", advResult, advDataStatus)) return false;

  scanResponseStatus.store(-1);
  const esp_err_t scanResult = esp_ble_gap_config_scan_rsp_data_raw(
      reinterpret_cast<uint8_t*>(&scanPayload[0]), scanPayload.size());
  if (!checkGapResult("Scan response", scanResult, scanResponseStatus)) return false;

  advertisingParams.adv_int_min = 0x40; // 40 ms
  advertisingParams.adv_int_max = 0x80; // 80 ms
  advertisingParams.adv_type = ADV_TYPE_IND; // undirected, connectable and scannable
  advertisingParams.own_addr_type = BLE_ADDR_TYPE_PUBLIC;
  advertisingParams.peer_addr_type = BLE_ADDR_TYPE_PUBLIC;
  advertisingParams.channel_map = ADV_CHNL_ALL;
  advertisingParams.adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY;
  advertisingConfigured = true;
  return true;
}

bool startAdvertisingConfirmed() {
  advertisingReady = false;
  if (!advertisingConfigured) return false;
  advStartStatus.store(-1);
  const esp_err_t request = esp_ble_gap_start_advertising(&advertisingParams);
  if (!checkGapResult("Advertising START", request, advStartStatus)) return false;
  advertisingReady = true;
  updateStatusLed();
  Serial.printf("[BLE] Advertising CONFIRMED: %s | MAC %s\n", kName, BLEDevice::getAddress().toString().c_str());
  return true;
}

void setupBle() {
  BLEDevice::init(kName);
  if (esp_bluedroid_get_status() != ESP_BLUEDROID_STATUS_ENABLED) {
    Serial.println("[BLE] Bluedroid initialization FAILED. Check board/core and power.");
    return;
  }
  BLEDevice::setCustomGapHandler(gapEvent);
  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new ServerEvents());
  BLEService* service = server->createService(kServiceUuid);

  BLECharacteristic* command = service->createCharacteristic(
      kOutputUuid, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  command->setCallbacks(new CommandEvents());

  notification = service->createCharacteristic(kNotifyUuid, BLECharacteristic::PROPERTY_NOTIFY);
  notification->addDescriptor(new BLE2902());
  service->start();

  // Keep the normal Arduino BLE GATT server but configure advertising via
  // ESP-IDF GAP to receive and inspect its completion events.
  if (!configureAdvertising()) {
    Serial.println("[BLE] Advertising setup failed. Reset ESP32 after checking the logged error.");
    return;
  }
  if (!startAdvertisingConfirmed()) {
    Serial.println("[BLE] Advertising did not start. Reset ESP32 after checking the logged error.");
  }
}

void updateConnection() {
  const uint32_t epoch = connectionEpoch.load();
  if (epoch != activeEpoch) {
    activeEpoch = epoch;
    waiting = false;
    advertisingReady = false;
    ledPattern.clearActivity();
    clearUartInput();

    if (connected.load()) {
      restartAdvertising = false;
      Serial.println("[BLE] Client connected.");
    } else {
      restartAdvertising = advertisingConfigured;
      restartAt = millis();
      Serial.println("[BLE] Client disconnected. Restarting advertising...");
    }
  }
  if (restartAdvertising && !connected.load() && millis() - restartAt >= kAdvertisingRestartMs) {
    restartAdvertising = false;
    if (!startAdvertisingConfirmed()) Serial.println("[BLE] Restart failed; reset ESP32 to retry.");
  }
}

void receiveUart() {
  carrera::Message reply;
  while (Serial2.available()) {
    const int byte = Serial2.read();
    if (byte < 0) break;
    if (!decoder.feed(static_cast<uint8_t>(byte), reply)) continue;
    if (!waiting || !connected.load() || activeEpoch != connectionEpoch.load()) continue;
    if (!carrera::validReply(reply, expected)) {
      printBytes("[CU] Unexpected/invalid reply: ", reply.bytes, reply.size);
      continue;
    }

    if (BRIDGE_VERBOSE_POLL || expected != '?') {
      printBytes("[CU RX] ", reply.bytes, reply.size);
    }
    if (expected == '0') firmwareValid = true;
    ledPattern.noteActivity(millis());
    // IMPORTANT: the BLE notification contains the full UART reply body,
    // including the command byte, WITHOUT the UART $/# delimiter.
    // RaceHubOS passes this form unchanged to its existing protocol parser.
    // Leaving '$' attached would make its BLE driver prepend a second byte.
    notification->setValue(reply.bytes, reply.size);
    notification->notify();
    waiting = false;
  }
  if (waiting && millis() - sentAt >= kResponseTimeoutMs) {
    Serial.printf("[CU] Timeout waiting for '%c'\n", expected);
    if (expected == '0') firmwareValid = false;
    waiting = false;
    decoder.reset();
  }
}

void dispatchCommand() {
  if (waiting || !connected.load() || activeEpoch != connectionEpoch.load()) return;
  QueuedCommand item;
  // Drain stale commands from an old BLE connection without replaying them.
  while (xQueueReceive(commands, &item, 0) == pdTRUE) {
    if (item.epoch != activeEpoch || !connected.load() || connectionEpoch.load() != activeEpoch) continue;
    clearUartInput();
    expected = item.message.bytes[0];
    sentAt = millis();
    waiting = sendUart(item.message);
    if (waiting) ledPattern.noteActivity(millis());
    else {
      if (expected == '0') firmwareValid = false;
      Serial.println("[CU] UART write failed.");
    }
    break;
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== Carrera ESP32 BLE-UART bridge v3 ===");
  statusled::begin();
  updateStatusLed();
  delay(300);
  Serial.printf("[UART] %lu baud, 8N1, RX GPIO%d, TX GPIO%d\n",
                static_cast<unsigned long>(kCuBaud), CARRERA_RX_PIN, CARRERA_TX_PIN);
  Serial.println("[USB] Type v to recheck CU firmware (BLE disconnected); a for BLE status.");
  Serial2.begin(kCuBaud, SERIAL_8N1, CARRERA_RX_PIN, CARRERA_TX_PIN);
  commands = xQueueCreate(8, sizeof(QueuedCommand));
  if (!commands) {
    Serial.println("[ERROR] Cannot allocate command queue.");
    while (true) {
      updateStatusLed();
      delay(10);
    }
  }
  delay(150);
  probeFirmware();
  setupBle();
  updateStatusLed();
}

void loop() {
  updateConnection();
  receiveUart();
  dispatchCommand();

  const unsigned invalid = rejectedCommands.exchange(0);
  const unsigned dropped = overflowCommands.exchange(0);
  if (invalid) Serial.printf("[BLE] Rejected %u unsupported or invalid command(s).\n", invalid);
  if (dropped) Serial.printf("[BLE] Queue full; dropped %u command(s).\n", dropped);

  while (Serial.available()) {
    const int key = Serial.read();
    if (key == 'v' || key == 'V') {
      if (!connected.load()) probeFirmware();
      else Serial.println("[USB] Disconnect RaceHubOS first to avoid interfering with its CU polling.");
    } else if (key == 'a' || key == 'A') {
      Serial.printf("[BLE] Client=%s, payload status=%d, scan response status=%d, last START status=%d\n",
                    connected.load() ? "connected" : "disconnected", advDataStatus.load(),
                    scanResponseStatus.load(), advStartStatus.load());
    }
  }
  updateStatusLed();
  delay(1);
}
