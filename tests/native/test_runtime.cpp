// Execute the production worker with a deterministic clock and a one-slot queue.
#include "MorseRuntime.h"
#include <Arduino.h>
#include <array>
#include <cassert>
#include <cstring>
#include <functional>
#include <iostream>
#include <utility>
#include <vector>

namespace {
using Color = std::array<uint8_t, 3>;
struct FakeKernel {
  Settings queued;
  bool occupied = false, allocated = false;
  bool failQueue = false, failTask = false, failOverwrite = false;
  bool outputConfigured = false;
  int creates = 0, deletes = 0, tasks = 0, overwrites = 0;
  uint32_t now = 0, stopAt = 0;
  TaskFunction_t worker = nullptr;
  void* context = nullptr;
  std::function<void()> onTick;
  std::vector<std::pair<uint32_t, bool>> edges;
  std::vector<std::pair<uint32_t, bool>> builtinEdges;
  std::vector<std::pair<uint32_t, Color>> colors;
} kernel;
struct StopWorker {};

void recordBuiltinColor(const Color& color) {
  if (kernel.colors.empty() || kernel.colors.back().second != color)
    kernel.colors.emplace_back(kernel.now, color);
  const bool on = color != Color{0, 0, 0};
  if (kernel.builtinEdges.empty() || kernel.builtinEdges.back().second != on)
    kernel.builtinEdges.emplace_back(kernel.now, on);
}

void assertBuiltinMirror() {
#if MORSE_MIRROR_BUILTIN_LED
  assert(kernel.builtinEdges == kernel.edges);
#else
  assert(kernel.builtinEdges.empty());
#endif
}

Settings settingsFor(const char* message, int wpm) {
  Settings settings;
  assert(normalizeSettings(message, wpm, settings) == SettingsError::None);
  return settings;
}

void runUntil(uint32_t stopAt, bool compareMirror = true) {
  assert(kernel.worker);
  kernel.stopAt = stopAt;
  try {
    kernel.worker(kernel.context);
    assert(false && "The worker must remain alive");
  } catch (const StopWorker&) {
    assert(kernel.now == stopAt + 1);
  }
  if (compareMirror) assertBuiltinMirror();
}

void testInitializationFailures() {
  kernel = {};
  MorseRuntime runtime;
  Settings initial = settingsFor("T", 10);
  assert(!runtime.isReady() && !runtime.apply(initial));
  Settings invalid = initial; invalid.wpm = 0;
  assert(!runtime.begin(invalid));
  assert(kernel.creates == 0 && kernel.edges.empty());
  assertBuiltinMirror();

  kernel.failQueue = true;
  assert(!runtime.begin(initial) && !runtime.isReady());
  assert(kernel.tasks == 0 && kernel.deletes == 0);
  assert(kernel.edges.size() == 1 && !kernel.edges.back().second);
  assertBuiltinMirror();

  kernel.failQueue = false; kernel.failTask = true;
  assert(!runtime.begin(initial) && !runtime.isReady());
  assert(kernel.deletes == 1 && !kernel.allocated);
  assertBuiltinMirror();
  assert(!runtime.apply(initial));

  kernel.failTask = false;
  assert(runtime.begin(initial) && runtime.isReady());
  const int creates = kernel.creates, tasks = kernel.tasks;
  assert(!runtime.begin(initial));
  assert(kernel.creates == creates && kernel.tasks == tasks);
  runUntil(1200);
  const std::vector<std::pair<uint32_t, bool>> expected{{0, false}, {840, true}, {1200, false}};
  assert(kernel.edges == expected);
}

void testLatestSettingsInterruptAndCopy() {
  kernel = {};
  MorseRuntime runtime;
  Settings initial = settingsFor("T", 10);
  assert(runtime.begin(initial));
  initial = settingsFor("E", 2); // Queues must copy the caller's value.
  kernel.onTick = [&] {
    if (kernel.now != 880) return;
    assert(kernel.edges.back().second);
    assert(runtime.apply(settingsFor("SOS", 5)));
    Settings latest = settingsFor("E", 2);
    assert(runtime.apply(latest));
    latest = settingsFor("T", 10);
    // apply() only queues work; GPIO changes belong to the worker.
    assert(kernel.edges.back().second);
  };
  runUntil(5680);
  // The in-progress dash stops, intermediate SOS is superseded, then E uses
  // the new speed: seven units (4200 ms) off, one unit (600 ms) on.
  const std::vector<std::pair<uint32_t, bool>> expected{
      {0, false}, {840, true}, {880, false}, {5080, true}, {5680, false}};
  assert(kernel.edges == expected);
}

void testRejectedUpdatesPreservePlayback() {
  kernel = {};
  MorseRuntime runtime;
  assert(runtime.begin(settingsFor("T", 10)));
  kernel.onTick = [&] {
    if (kernel.now != 880) return;
    const int overwrites = kernel.overwrites;
    Settings invalid = settingsFor("E", 2); invalid.message[0] = 'e';
    assert(!runtime.apply(invalid) && kernel.overwrites == overwrites);
    kernel.failOverwrite = true;
    assert(!runtime.apply(settingsFor("E", 2)));
    kernel.failOverwrite = false;
  };
  runUntil(1200);
  const std::vector<std::pair<uint32_t, bool>> expected{{0, false}, {840, true}, {1200, false}};
  assert(kernel.edges == expected);
}
} // namespace

QueueHandle_t xQueueCreate(UBaseType_t length, UBaseType_t itemSize) {
  ++kernel.creates;
  assert(length == 1 && itemSize == sizeof(Settings) && !kernel.allocated);
  if (kernel.failQueue) return nullptr;
  kernel.allocated = true;
  kernel.occupied = false;
  return &kernel.queued;
}
BaseType_t xQueueOverwrite(QueueHandle_t queue, const void* item) {
  assert(kernel.allocated && queue == &kernel.queued);
  ++kernel.overwrites;
  if (kernel.failOverwrite) return pdFALSE;
  std::memcpy(&kernel.queued, item, sizeof(Settings));
  kernel.occupied = true;
  return pdPASS;
}
BaseType_t xQueueReceive(QueueHandle_t queue, void* item, TickType_t wait) {
  assert(kernel.allocated && queue == &kernel.queued && wait == 0);
  if (!kernel.occupied) return pdFALSE;
  std::memcpy(item, &kernel.queued, sizeof(Settings));
  kernel.occupied = false;
  return pdTRUE;
}
void vQueueDelete(QueueHandle_t queue) {
  assert(kernel.allocated && queue == &kernel.queued);
  ++kernel.deletes;
  kernel.allocated = false;
  kernel.occupied = false;
}
BaseType_t xTaskCreate(TaskFunction_t task, const char*, uint32_t,
                       void* context, UBaseType_t, TaskHandle_t*) {
  ++kernel.tasks;
  if (kernel.failTask) return pdFALSE;
  kernel.worker = task;
  kernel.context = context;
  return pdPASS;
}
void vTaskDelay(TickType_t ticks) {
  assert(ticks > 0);
  kernel.now += ticks;
  if (kernel.now > kernel.stopAt) throw StopWorker{};
  if (kernel.onTick) kernel.onTick();
}
unsigned long millis() { return kernel.now; }
void digitalWrite(uint8_t pin, uint8_t value) {
  assert(value == LOW || value == HIGH);
  auto* edges = &kernel.edges;
#if MORSE_MIRROR_BUILTIN_LED
  if (pin == LED_BUILTIN) {
    const uint8_t level = value == HIGH ? RGB_BRIGHTNESS : 0;
    recordBuiltinColor({level, level, level});
    return;
  }
  else
#endif
  {
    assert(pin == MORSE_OUTPUT_PIN && kernel.outputConfigured);
  }
  const bool high = value == HIGH;
  if (edges->empty() || edges->back().second != high)
    edges->emplace_back(kernel.now, high);
}
void rgbLedWrite(uint8_t pin, uint8_t red, uint8_t green, uint8_t blue) {
  assert(pin == LED_BUILTIN);
  recordBuiltinColor({red, green, blue});
}
void pinMode(uint8_t pin, uint8_t mode) {
  assert(pin == MORSE_OUTPUT_PIN && mode == OUTPUT);
  assert(kernel.edges.empty() || !kernel.edges.back().second);
  kernel.outputConfigured = true;
}

void testPauseAcknowledgement() {
  kernel = {};
  MorseRuntime runtime;
  assert(runtime.begin(settingsFor("T",10)));
  kernel.onTick = [&]( ) {
    if(kernel.now == 880) { runtime.requestPause(); assert(!runtime.isPaused()); }
    if(kernel.now == 881) {
      assert(runtime.isPaused() && !kernel.edges.back().second);
      assertBuiltinMirror();
    }
    if(kernel.now == 2000) assert(runtime.apply(settingsFor("E",10)));
  };
  runUntil(2960);
  const std::vector<std::pair<uint32_t,bool>> expected{{0,false},{840,true},{880,false},{2840,true},{2960,false}};
  assert(kernel.edges == expected);
}

void testWifiIndicatorAndPlaybackPriority() {
  kernel = {};
  MorseRuntime runtime;
  assert(runtime.begin(settingsFor("T", 10)));
  kernel.onTick = [&] {
    if (kernel.now == 880 || kernel.now == 4600) runtime.requestPause();
    if (kernel.now == 920 || kernel.now == 4640) {
      assert(runtime.isPaused() && !kernel.edges.back().second);
      runtime.setWifiActive(true);
    }
    if (kernel.now == 1600) assert(runtime.apply(settingsFor("E", 10)));
    if (kernel.now == 2000) {
      kernel.failOverwrite = true;
      assert(!runtime.apply(settingsFor("SOS", 5)));
      kernel.failOverwrite = false;
    }
    if ((kernel.now > 920 && kernel.now < 3600)
        || (kernel.now > 4640 && kernel.now < 5200)) {
      // Resume requests cannot interrupt the indicator while the radio is on.
      assert(runtime.isPaused() && !kernel.edges.back().second);
#if MORSE_MIRROR_BUILTIN_LED
      assert((kernel.colors.back().second == Color{0, RGB_BRIGHTNESS, 0}));
#endif
    }
    if (kernel.now == 3600 || kernel.now == 5200) {
      runtime.setWifiActive(false);
      assert(runtime.apply(settingsFor("E", 10)));
    }
  };
  runUntil(6160, false);
  const std::vector<std::pair<uint32_t, bool>> expected{
      {0, false}, {840, true}, {880, false}, {4440, true}, {4560, false},
      {6040, true}, {6160, false}};
  assert(kernel.edges == expected);
#if MORSE_MIRROR_BUILTIN_LED
  const Color off{0, 0, 0}, white{RGB_BRIGHTNESS, RGB_BRIGHTNESS, RGB_BRIGHTNESS};
  const Color green{0, RGB_BRIGHTNESS, 0};
  const std::vector<std::pair<uint32_t, Color>> colors{
      {0, off}, {840, white}, {880, off}, {920, green}, {3600, off},
      {4440, white}, {4560, off}, {4640, green}, {5200, off},
      {6040, white}, {6160, off}};
  assert(kernel.colors == colors);
#else
  assert(kernel.colors.empty());
#endif
}

int main() {
  testPauseAcknowledgement();
  testInitializationFailures();
  testLatestSettingsInterruptAndCopy();
  testRejectedUpdatesPreservePlayback();
  testWifiIndicatorAndPlaybackPriority();
  std::cout << "PASS production runtime: startup failures, retry, queue ownership, latest update, pulse interruption and rejected updates\n";
#if MORSE_MIRROR_BUILTIN_LED
  std::cout << "PASS S3 builtin LED Morse mirror and steady green Wi-Fi priority across repeated sessions\n";
#endif
}
