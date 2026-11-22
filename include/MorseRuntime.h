#ifndef MORSE_RUNTIME_H
#define MORSE_RUNTIME_H

#include "Settings.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

// Static lifetime. The queue copies settings; only the worker owns the engine and RGB output.
class MorseRuntime {
public:
  bool begin(const Settings& initial);
  bool apply(const Settings& settings);
  void setWifiActive(bool active);
  void requestPause() { paused.store(false); pauseRequested.store(true); }
  bool isPaused() const { return paused.load(); }
  bool isReady() const { return ready; }
private:
  static void run(void* context);
  QueueHandle_t queue = nullptr;
  bool ready = false;
  std::atomic<bool> pauseRequested{false};
  std::atomic<bool> paused{false};
  std::atomic<bool> wifiActive{false};
};

#endif
