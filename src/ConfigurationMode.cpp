#include "ConfigurationMode.h"

bool ConfigurationButton::update(uint32_t now, bool pressed) {
  if (!initialized) {
    initialized = true;
    raw = stable = pressed;
    changedAt = pressedAt = now;
    return false;
  }
  if (pressed != raw) {
    raw = pressed;
    changedAt = now;
  }
  if (static_cast<uint32_t>(now - changedAt) < 50) return false;
  if (!raw) {
    stable = false;
    armed = true;
    fired = false;
    return false;
  }
  if (!stable) {
    stable = true;
    pressedAt = now;
  }
  if (armed && !fired && static_cast<uint32_t>(now - pressedAt) >= 2000) {
    fired = true;
    return true;
  }
  return false;
}

void ConfigurationMode::finishExit() {
  if (!services.stopNetwork()) {
    current = State::Fault;
    return;
  }
  services.resumePlayback();
  current = State::Playing;
}

void ConfigurationMode::tick(uint32_t now, bool pressed) {
  const bool activated = button.update(now, pressed);
  switch (current) {
    case State::Playing:
      if (activated) {
        services.requestPause();
        enteredAt = now;
        current = State::Entering;
      }
      break;
    case State::Entering:
      if (services.isPaused()) {
        if (services.startNetwork(now)) current = State::Configuring;
        else finishExit();
      } else if (static_cast<uint32_t>(now - enteredAt) >= 1000) {
        // No radio was started; cancel any outstanding pause request as well.
        services.resumePlayback();
        current = State::Playing;
      }
      break;
    case State::Configuring:
      if (services.saveFinished()) {
        current = State::Exiting;
        if (static_cast<int32_t>(now - services.saveFinishedAt()) >= 1000) finishExit();
      } else if (activated || static_cast<int32_t>(now - services.lastActivity()) >= 300000) {
        current = State::Exiting;
        finishExit();
      }
      break;
    case State::Exiting:
      if (static_cast<int32_t>(now - services.saveFinishedAt()) >= 1000) finishExit();
      break;
    case State::Fault:
      if (activated) finishExit();
      break;
  }
}
