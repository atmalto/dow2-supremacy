#include "hero_map_file.h"

#include <windows.h>

#include <fstream>
#include <iterator>
#include <string>

#include "dll_log.h"

namespace {
// version.dll is loaded from the folder of the game's exe.
std::string game_folder() {
  char path[MAX_PATH];
  const std::string exe(path, GetModuleFileNameA(nullptr, path, MAX_PATH));
  return exe.substr(0, exe.find_last_of('\\') + 1);
}

HeroMap read_hero_map() {
  std::ifstream file(game_folder() + "supremacy_heroes.txt", std::ios::binary);
  if (!file) {
    write_log("hero map: no supremacy_heroes.txt beside the game, no hero is matched");
    return {};
  }
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  const HeroMap map = parse_hero_map(text);
  write_log("hero map: %d lines from supremacy_heroes.txt", static_cast<int>(map.size()));
  return map;
}
}  // namespace

const HeroMap& hero_map_beside_game() {
  static const HeroMap map = read_hero_map();
  return map;
}
