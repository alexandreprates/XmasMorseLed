#include "MorseRuntime.h"
#include "MorseTransmitter.h"
#include <Arduino.h>
#include <type_traits>

static_assert(std::is_trivially_copyable<Settings>::value, "FreeRTOS queues require value-copyable settings");

namespace {
void writeMorseOutputs(bool high) {
  digitalWrite(MORSE_OUTPUT_PIN, high ? HIGH : LOW);
#if MORSE_MIRROR_BUILTIN_LED
  // LED_BUILTIN is an Arduino RGB alias on S3, not the raw GPIO48 pin.
  digitalWrite(LED_BUILTIN, high ? HIGH : LOW);
#endif
}
}

bool MorseRuntime::begin(const Settings& initial) {
  if (ready || !isCanonical(initial)) return false;
  pinMode(MORSE_OUTPUT_PIN, OUTPUT);
  writeMorseOutputs(false);
  queue = xQueueCreate(1, sizeof(Settings));
  if (!queue) return false;
  xQueueOverwrite(queue, &initial);
  if (xTaskCreate(run, "morse", 3072, this, 2, nullptr) != pdPASS) {
    vQueueDelete(queue);
    queue = nullptr;
    return false;
  }
  ready = true;
  return true;
}

bool MorseRuntime::apply(const Settings& settings) {
  if (!ready || !isCanonical(settings) || xQueueOverwrite(queue, &settings) != pdPASS) return false;
  pauseRequested.store(false);
  return true;
}

void MorseRuntime::setWifiActive(bool active) {
  wifiActive.store(active);
}

void MorseRuntime::run(void* context) {
  auto& self = *static_cast<MorseRuntime*>(context);
  MorseTransmitter transmitter;
  transmitter.begin([](bool high, void*) { writeMorseOutputs(high); });
  Settings next;
#if MORSE_MIRROR_BUILTIN_LED
  bool indicatedWifi = false;
#endif
  while (true) {
    const bool wifiOn = self.wifiActive.load();
    if (self.pauseRequested.load() || wifiOn) {
      transmitter.stop();
      self.paused.store(true);
    } else {
      if (xQueueReceive(self.queue, &next, 0) == pdTRUE) transmitter.configure(next, millis());
      self.paused.store(false);
    }
#if MORSE_MIRROR_BUILTIN_LED
    if (wifiOn != indicatedWifi) {
      // Only this worker writes RGB, including during radio startup/shutdown.
      rgbLedWrite(LED_BUILTIN, 0, wifiOn ? RGB_BRIGHTNESS : 0, 0);
      indicatedWifi = wifiOn;
    }
#endif
    transmitter.update(millis());
    vTaskDelay(1);
  }
}
