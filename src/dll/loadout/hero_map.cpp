#include "hero_map.h"

#include <sstream>

#include "unit_path.h"

namespace {
std::string trimmed(const std::string& text) {
  const std::size_t from = text.find_first_not_of(" \t\r");
  if (from == std::string::npos) return std::string();
  return text.substr(from, text.find_last_not_of(" \t\r") - from + 1);
}
}  // namespace

HeroMap parse_hero_map(const std::string& text) {
  HeroMap map;
  // Notepad may start the file with a UTF-8 byte order mark.
  std::istringstream lines(text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? text.substr(3) : text);
  for (std::string line; std::getline(lines, line);) {
    const std::string content = trimmed(line);
    const std::size_t equals = content.find('=');
    if (content.empty() || content[0] == '#' || equals == std::string::npos) continue;
    const HeroMapLineRecord pair = {trimmed(content.substr(0, equals)), trimmed(content.substr(equals + 1))};
    if (!pair.skirmish.empty() && !pair.last_stand.empty()) map.push_back(pair);
  }
  return map;
}

int find_mapped_hero(const HeroMap& map, const std::string& picked_unit, const std::vector<std::string>& heroes) {
  for (const HeroMapLineRecord& line : map) {
    if (!is_same_unit(line.skirmish, picked_unit)) continue;
    const int hero = find_unit(heroes, line.last_stand);
    if (hero >= 0) return hero;
  }
  return -1;
}

std::vector<std::string> unknown_map_heroes(const HeroMap& map, const std::vector<std::string>& heroes) {
  std::vector<std::string> unknown;
  for (const HeroMapLineRecord& line : map) {
    if (find_unit(heroes, line.last_stand) < 0) unknown.push_back(line.last_stand);
  }
  return unknown;
}
