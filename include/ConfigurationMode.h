#ifndef CONFIGURATION_MODE_H
#define CONFIGURATION_MODE_H

#include <cstdint>

// Raw input is active-high here; the GPIO adapter converts the active-low pin.
class ConfigurationButton {
public:
  bool update(uint32_t now, bool pressed);
private:
  bool initialized = false;
  bool raw = false;
  bool stable = false;
  bool armed = false;
  bool fired = false;
  uint32_t changedAt = 0;
  uint32_t pressedAt = 0;
};

class ModeServices {
public:
  virtual ~ModeServices() = default;
  virtual void requestPause() = 0;
  virtual bool isPaused() const = 0;
  virtual bool startNetwork(uint32_t now) = 0;
  // Must close HTTP before reading saved settings or resuming playback.
  virtual bool stopNetwork() = 0;
  virtual void resumePlayback() = 0;
  virtual uint32_t lastActivity() const = 0;
  // Published only after the successful-save response attempt has completed.
  virtual bool saveFinished() const = 0;
  virtual uint32_t saveFinishedAt() const = 0;
};

class ConfigurationMode {
public:
  enum class State { Playing, Entering, Configuring, Exiting, Fault };
  explicit ConfigurationMode(ModeServices& services) : services(services) {}
  void tick(uint32_t now, bool pressed);
  State state() const { return current; }
private:
  void finishExit();
  ModeServices& services;
  ConfigurationButton button;
  State current = State::Playing;
  uint32_t enteredAt = 0;
};

#endif
