#include "ConfigApi.h"
#include <cassert>
#include <iostream>
#include <string>

class Storage : public SettingsStorage {
public:
  bool fail = false;
  int writes = 0;
  bool read(SettingsRecord&) override { return false; }
  bool write(const SettingsRecord&) override { ++writes; return !fail; }
};
int main() {
  Storage storage;
  Configuration config(storage);
  config.begin();
  assert(configResponse(config).body == "{\"message\":\"FELIZ NATAL!\",\"wpm\":5}");
  auto response = saveConfig(config, "message=++hello+++world%21++&wpm=10");
  assert(response.status == 200 && response.restart && response.body == "{\"message\":\"HELLO WORLD!\",\"wpm\":10}");
  assert(saveConfig(config, "wpm=10&message=HELLO+WORLD!").status == 200 && storage.writes == 1);
  assert(saveConfig(config, "message=A%2BB%3DC%26&wpm=5").status == 400);
  assert(saveConfig(config, "message=A%2BB%3DC&wpm=5").status == 200);
  assert(std::string(config.current().message) == "A+B=C");
  assert(saveConfig(config, "message=A%2BB%3DC&wpm=2").status == 200);
  assert(saveConfig(config, "message=A%2BB%3DC&wpm=10").status == 200);
  const auto previous = config.current();
  for (const char* body : {"", "message=E", "wpm=5", "message=&wpm=5", "message=+++&wpm=5", "message=E&wpm=1", "message=E&wpm=11", "message=E&wpm=-5", "message=E&wpm=5.0", "message=E&wpm=1e1", "message=E&wpm=", "message=E&wpm=123456789", "message=E&wpm=5&wpm=30", "message=E&message=T&wpm=5", "message=E&wpm=5&x=1", "message=E&wpm=5&", "message=%&wpm=5", "message=%GG&wpm=5", "message=E%00E&wpm=5", "message=Ol%C3%A1&wpm=5", "message=%3Cscript%3E&wpm=5", "message=%22E%22&wpm=5"}) {
    response = saveConfig(config, body);
    assert(response.status == 400 && !response.restart);
    assert(sameSettings(previous, config.current()));
  }
  assert(saveConfig(config, std::string(1025, 'a')).status == 413);
  assert(saveConfig(config, "message=" + std::string(121, 'E') + "&wpm=5").status == 400);
  assert(saveConfig(config, "message=" + std::string(120, 'E') + "&wpm=5").status == 200);
  const auto beforeFailure = config.current(); storage.fail = true;
  response = saveConfig(config, "message=SOS&wpm=5");
  assert(response.status == 500 && !response.restart && sameSettings(beforeFailure, config.current()));
  std::cout << "PASS API normalization, form decoding, validation, size limit, duplicate fields, persistence failure and restart contract\n";
}
