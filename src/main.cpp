#include <Arduino.h>
#include "Configuration.h"
#include "ConfigurationMode.h"
#include "ConfigurationServer.h"
#include "MorseRuntime.h"
#include "PreferencesStorage.h"

namespace {
PreferencesStorage storage;
Configuration configuration(storage);
MorseRuntime morse;
ConfigurationServer server(configuration, morse);
static_assert(CONFIG_BUTTON_PIN != MORSE_OUTPUT_PIN, "Button and Morse pins must differ");
class DeviceModes final : public ModeServices {
public:
  void requestPause() override { morse.requestPause(); }
  bool isPaused() const override { return morse.isPaused(); }
  bool startNetwork(uint32_t) override { return server.begin(); }
  bool stopNetwork() override {
    const bool stopped = server.stop();
    if (!stopped) Serial.println("Network shutdown failed; tree remains off");
    return stopped;
  }
  void resumePlayback() override {
    if (!morse.apply(configuration.current())) Serial.println("Morse resume failed");
  }
  uint32_t lastActivity() const override { return server.lastActivity(); }
  bool saveFinished() const override { return server.saveFinished(); }
  uint32_t saveFinishedAt() const override { return server.saveFinishedAt(); }
} services;
ConfigurationMode modes(services);
}

void setup() {
  pinMode(MORSE_OUTPUT_PIN, OUTPUT);
  digitalWrite(MORSE_OUTPUT_PIN, LOW);
  // Both the external C6 button and the onboard S3 BOOT button are active-low.
  pinMode(CONFIG_BUTTON_PIN, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.println(configuration.begin() ? "Restored saved settings" : "Using default settings");
  if (!morse.begin(configuration.current())) Serial.println("Morse task initialization failed; output remains off");

}

void loop() {
  modes.tick(millis(), digitalRead(CONFIG_BUTTON_PIN) == LOW);
  delay(10);
}
