#line 1 "C:\\Users\\soyko\\Documents\\esp32_marauder\\ESP32Marauder\\esp32_marauder\\MobileAP.h"
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <DNSServer.h>

class MobileAPClass {
public:
  void begin();
  void update();
  void startAP();
  void stopAP(bool for_burst = false);

  bool isActive() const { return ap_active; }
  bool isWifiManaged() const { return wifi_managed; }

  // Opt-in timed burst mode: pauses AP cleanly for exclusive WiFi scans/attacks,
  // preserves all logs in the 32 KB circular buffer, and auto-restores AP.
  void setBurstEnabled(bool en, uint16_t duration_sec = 0);
  bool isBurstEnabled() const { return burst_enabled; }
  bool isBurstActive() const { return burst_active; }
  uint16_t getBurstDuration() const { return burst_duration_sec; }
  uint32_t getBurstRemainingSec() const;

  void enterBurstNow();
  void endBurst(bool aborted = false);

  bool enqueueCommand(const String& cmd);
  static bool isExclusiveWifiMode(uint8_t scan_mode);

private:
  void registerRoutes();
  bool popCommand(String& out_cmd);

  bool ap_active = false;
  bool wifi_managed = false;
  bool routes_registered = false;

  bool burst_enabled = false;
  bool burst_active = false;
  uint16_t burst_duration_sec = 15;
  unsigned long burst_end_ms = 0;

  unsigned long button_press_start = 0;
  bool button_pressed = false;
  unsigned long last_enqueue_ms = 0;

  static constexpr int CMD_QUEUE_SIZE = 8;
  String cmd_queue[CMD_QUEUE_SIZE];
  int cmd_head = 0;
  int cmd_tail = 0;
  int cmd_count = 0;
  portMUX_TYPE cmd_mux = portMUX_INITIALIZER_UNLOCKED;

  DNSServer dnsServer;
  AsyncWebServer server{80};
};

extern MobileAPClass MobileAP;
void mobileLogWrite(uint8_t c);
String getMobileLogs();
uint32_t getMobileLogSeq();
