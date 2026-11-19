#include "ConfigurationMode.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
struct Services : ModeServices {
  bool paused = false, startOk = true, stopOk = true, saved = false;
  uint32_t activity = 0, savedAt = 0;
  std::vector<std::string> calls;
  void requestPause() override { calls.emplace_back("pause"); }
  bool isPaused() const override { return paused; }
  bool startNetwork(uint32_t now) override {
    assert(paused);
    activity = now; saved = false;
    calls.emplace_back("start"); return startOk;
  }
  bool stopNetwork() override { calls.emplace_back("stop"); return stopOk; }
  void resumePlayback() override { calls.emplace_back("resume"); paused = false; }
  uint32_t lastActivity() const override { return activity; }
  bool saveFinished() const override { return saved; }
  uint32_t saveFinishedAt() const override { return savedAt; }
};
using State = ConfigurationMode::State;

void hold(ConfigurationMode& mode, uint32_t start) {
  mode.tick(start, false); mode.tick(start + 50, false);
  mode.tick(start + 100, true); mode.tick(start + 150, true);
  mode.tick(start + 2149, true); mode.tick(start + 2150, true);
}

void testButton() {
  ConfigurationButton button;
  assert(!button.update(0, true));
  assert(!button.update(5000, true)); // Stuck at boot is never an action.
  assert(!button.update(5010, false));
  assert(!button.update(5060, false));
  assert(!button.update(5100, true));
  assert(!button.update(5120, false)); // Bounce cancels the candidate press.
  assert(!button.update(5150, true));
  assert(!button.update(5199, true));
  assert(!button.update(5200, true));
  assert(!button.update(7199, true));
  assert(button.update(7200, true));
  assert(!button.update(12000, true));
  assert(!button.update(12010, false));
  assert(!button.update(12060, false));
  assert(!button.update(12100, true));
  assert(!button.update(12150, true));
  assert(button.update(14150, true));

  ConfigurationButton wrapped;
  const uint32_t base = UINT32_MAX - 100;
  assert(!wrapped.update(base, false));
  assert(!wrapped.update(base + 50, false));
  assert(!wrapped.update(base + 60, true));
  assert(!wrapped.update(base + 110, true));
  assert(wrapped.update(base + 2110, true));
}

void testAcknowledgementAndSave() {
  Services services;
  ConfigurationMode mode(services);
  hold(mode, 0);
  assert(mode.state() == State::Entering);
  assert(services.calls == std::vector<std::string>{"pause"});
  mode.tick(2200, true);
  assert(services.calls.size() == 1);
  services.paused = true;
  mode.tick(2300, true);
  assert(mode.state() == State::Configuring);
  services.activity = 2301;
  mode.tick(2300, true); // HTTP timestamp may be newer than the main-loop snapshot.
  assert(mode.state() == State::Configuring);
  services.saved = true; services.savedAt = 2401;
  mode.tick(2400, true);
  assert(mode.state() == State::Exiting);
  services.savedAt = 2400;
  mode.tick(2400, true);
  assert(mode.state() == State::Exiting);
  mode.tick(3399, true);
  assert(services.calls.size() == 2);
  mode.tick(3400, true);
  assert(mode.state() == State::Playing);
  assert((services.calls == std::vector<std::string>{"pause", "start", "stop", "resume"}));
  mode.tick(10000, true);
  assert(mode.state() == State::Playing); // Same hold never reopens the network.
}

void testTimeoutCancelAndRecovery() {
  Services services;
  ConfigurationMode mode(services);
  hold(mode, 0);
  mode.tick(3150, false);
  assert(mode.state() == State::Playing);
  assert((services.calls == std::vector<std::string>{"pause", "resume"}));
  hold(mode, 4000);
  services.paused = true; services.startOk = false;
  mode.tick(6200, true);
  assert(mode.state() == State::Playing);
  assert(services.calls.back() == "resume");
  services.startOk = true;
  hold(mode, 7000); services.paused = true; mode.tick(9200, true);
  assert(mode.state() == State::Configuring);
  services.activity = 10000;
  mode.tick(309999, false);
  assert(mode.state() == State::Configuring);
  services.stopOk = false;
  mode.tick(310000, false);
  assert(mode.state() == State::Fault);
  assert(services.calls.back() == "stop");
  services.stopOk = true;
  hold(mode, 311000);
  assert(mode.state() == State::Playing);
  hold(mode, 314000); services.paused = true; mode.tick(316200, true);
  hold(mode, 317000);
  assert(mode.state() == State::Playing); // Explicit cancellation.
}

void testWrapAndSavePriority() {
  Services services;
  ConfigurationMode mode(services);
  const uint32_t base = UINT32_MAX - 10000;
  hold(mode, base); services.paused = true; mode.tick(base + 2200, true);
  services.activity = base + 2200;
  mode.tick(base + 302199, false);
  assert(mode.state() == State::Configuring);
  services.saved = true; services.savedAt = base + 302200;
  mode.tick(base + 302200, false); // Save response grace wins over idle expiry.
  assert(mode.state() == State::Exiting);
  mode.tick(base + 303200, false);
  assert(mode.state() == State::Playing);
}
}

int main() {
  testButton(); testAcknowledgementAndSave(); testTimeoutCancelAndRecovery(); testWrapAndSavePriority();
  std::cout << "PASS button debounce/hold/boot, pause acknowledgement, save grace, idle/cancel, failure recovery and rollover\n";
}
