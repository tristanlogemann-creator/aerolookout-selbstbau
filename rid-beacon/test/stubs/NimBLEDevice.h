// Stand-in for NimBLE: remembers every advertisement that would go on air.
#pragma once
#include <string>
#include <vector>
enum { ESP_PWR_LVL_P6, ESP_PWR_LVL_P9, BLE_GAP_CONN_MODE_NON };
struct NimBLEAdvertisementData { std::string s; void addData(std::string d) { s += d; } };
extern std::vector<std::string> onAir;
struct NimBLEAdvertising {
  std::string cur;
  void stop() {}
  void start() { onAir.push_back(cur); }
  void setAdvertisementData(NimBLEAdvertisementData &d) { cur = d.s; }
  void setAdvertisementType(int) {}
  void setScanResponse(bool) {}
  void setMinInterval(int) {}
  void setMaxInterval(int) {}
};
struct NimBLEDevice {
  static void init(const char *) {}
  static void setPower(int) {}
  static NimBLEAdvertising *getAdvertising() { static NimBLEAdvertising a; return &a; }
};
