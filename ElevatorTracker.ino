#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <esp_bt.h>
#include "webpage.h"

#define USE_SOFT_AP 1

// const char* AP_SSID = "ElevatorTracker";
// const char* AP_PASSWORD = "Elevator123";
// const char* ROUTER_SSID = "INSERTWIFINAMEHERE";
// const char* ROUTER_PASSWORD = "INSERTWIFIPASSWORDHERE";

WebServer server(80);
BLEScan* bleScanner;

// Settings
constexpr int RSSI_ENTER = -70;
constexpr int RSSI_STAY = -85;
constexpr uint32_t FORGET_AFTER_MS = 30000;
constexpr uint32_t MAX_TRACKING_MS = 240000;
constexpr uint32_t RECORD_RETENTION_MS = 120000;
constexpr uint16_t MAX_DEVICES = 256;
constexpr uint16_t BUSY_THRESHOLD = 10;
constexpr uint16_t CROWDED_THRESHOLD = 20;
constexpr uint8_t HISTORY_POINTS = 12;
constexpr uint32_t HISTORY_INTERVAL_MS = 300000;

struct Device {
  uint64_t address;
  uint32_t firstSeen;
  uint32_t lastSeen;
  int8_t rssi;
  bool seen;
  bool active;
  bool timedOut;
};

Device devices[MAX_DEVICES];
uint16_t deviceCount = 0;
uint16_t activeDevices = 0;
uint32_t lastScanUpdate = 0;

uint16_t history[HISTORY_POINTS] = {0};
uint8_t historyCount = 0;
uint8_t historyIndex = 0;
uint32_t lastHistoryUpdate = 0;

uint64_t addressToNumber(const uint8_t* address) {
  uint64_t result = 0;
  for (int i = 0; i < 6; i++) result = (result << 8) | address[i];
  return result;
}

const char* trafficStatus() {
  if (activeDevices >= CROWDED_THRESHOLD) return "crowded";
  if (activeDevices >= BUSY_THRESHOLD) return "busy";
  return "normal";
}

// Web server
void handleHome() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus() {
  char json[256];
  int position = snprintf(json, sizeof(json),
    "{\"active_devices\":%u,\"status\":\"%s\",\"updated_ago_s\":%lu,\"history\":[",
    activeDevices, trafficStatus(), (unsigned long)((millis() - lastScanUpdate) / 1000));

  uint8_t firstIndex = historyCount == HISTORY_POINTS ? historyIndex : 0;
  for (uint8_t i = 0; i < historyCount; i++) {
    uint8_t index = (firstIndex + i) % HISTORY_POINTS;
    position += snprintf(json + position, sizeof(json) - position,
      "%s%u", i ? "," : "", history[index]);
  }
  snprintf(json + position, sizeof(json) - position, "]}");

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void startWiFi() {
#if USE_SOFT_AP
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(true);
  WiFi.softAP(AP_SSID, AP_PASSWORD, 1, false, 2);
#else
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(true);
  WiFi.begin(ROUTER_SSID, ROUTER_PASSWORD);
  uint32_t startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) delay(250);
#endif
}

void startWebServer() {
  server.on("/", HTTP_GET, handleHome);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.begin();
}

// BLE scanning and tracking
class DeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice device) override {
    int rssi = device.getRSSI();
    if (rssi < RSSI_STAY) return;

    uint64_t address = addressToNumber(device.getAddress().getNative());
    uint32_t now = millis();

    for (uint16_t i = 0; i < deviceCount; i++) {
      Device& tracked = devices[i];
      if (tracked.address != address) continue;
      if (tracked.timedOut) return;
      if (rssi < (tracked.active ? RSSI_STAY : RSSI_ENTER)) return;

      tracked.seen = true;
      tracked.rssi = rssi;
      tracked.lastSeen = now;
      return;
    }

    if (rssi < RSSI_ENTER || deviceCount >= MAX_DEVICES) return;

    Device& newDevice = devices[deviceCount++];
    newDevice.address = address;
    newDevice.firstSeen = now;
    newDevice.lastSeen = now;
    newDevice.rssi = rssi;
    newDevice.seen = true;
    newDevice.active = false;
    newDevice.timedOut = false;
  }
};

void updateDevices(uint32_t now) {
  uint16_t activeCount = 0;

  for (uint16_t i = 0; i < deviceCount;) {
    Device& device = devices[i];

    if (device.seen) {
      if (!device.active && !device.timedOut) {
        device.active = true;
        device.firstSeen = device.lastSeen;
      }
      if (device.active && now - device.firstSeen >= MAX_TRACKING_MS) {
        device.active = false;
        device.timedOut = true;
      }
      device.seen = false;
    } else if (device.active && now - device.lastSeen >= FORGET_AFTER_MS) {
      device.active = false;
    }

    if (!device.active && !device.timedOut &&
        now - device.lastSeen > RECORD_RETENTION_MS) {
      devices[i] = devices[--deviceCount];
      continue;
    }

    if (device.active) activeCount++;
    i++;
  }

  activeDevices = activeCount;
  lastScanUpdate = now;
}

void updateHistory(uint32_t now) {
  if (now - lastHistoryUpdate < HISTORY_INTERVAL_MS) return;
  history[historyIndex] = activeDevices;
  historyIndex = (historyIndex + 1) % HISTORY_POINTS;
  if (historyCount < HISTORY_POINTS) historyCount++;
  lastHistoryUpdate = now;
}

void setup() {
  setCpuFrequencyMhz(80);
  startWiFi();
  startWebServer();

  esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);
  BLEDevice::init("");
  bleScanner = BLEDevice::getScan();
  bleScanner->setAdvertisedDeviceCallbacks(new DeviceCallbacks(), false);
  bleScanner->setActiveScan(false);
  bleScanner->setInterval(100);
  bleScanner->setWindow(80);

  lastHistoryUpdate = millis();
  lastScanUpdate = millis();
}

void loop() {
  server.handleClient();
  bleScanner->start(5, false);
  bleScanner->clearResults();

  uint32_t now = millis();
  updateDevices(now);
  updateHistory(now);

  server.handleClient();
  delay(250);
}