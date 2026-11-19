#ifndef CONFIGURATION_SERVER_H
#define CONFIGURATION_SERVER_H

#include "ConfigApi.h"
#include <atomic>
#include "MorseRuntime.h"
#include <AsyncUDP.h>
#include <esp_http_server.h>

class ConfigurationServer {
public:
  ConfigurationServer(Configuration& configuration, MorseRuntime& morse)
      : configuration(configuration), morse(morse) {}
  bool begin();
  bool stop();
  uint32_t lastActivity() const { return activity.load(); }
  bool saveFinished() const { return saved.load(); }
  uint32_t saveFinishedAt() const { return savedAt.load(); }
private:
  bool failStartup();
  static esp_err_t redirectToPortal(httpd_req_t* request);
  static esp_err_t touch(httpd_req_t* request);
  static esp_err_t page(httpd_req_t* request);
  static esp_err_t getConfig(httpd_req_t* request);
  static esp_err_t postConfig(httpd_req_t* request);
  static esp_err_t respond(httpd_req_t* request, const ApiResponse& response);
  static esp_err_t reject(httpd_req_t* request, const ApiResponse& response);
  Configuration& configuration;
  MorseRuntime& morse;
  httpd_handle_t server = nullptr;
  AsyncUDP dns;
  std::atomic<bool> closing{false}, saved{false};
  std::atomic<uint32_t> activity{0}, savedAt{0};
};

#endif
