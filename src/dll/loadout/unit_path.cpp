#include "unit_path.h"

#include <cstring>

namespace {
std::string without_extension(const std::string& path) {
  const std::size_t dot = path.rfind(".rbf");
  return dot == std::string::npos ? path : path.substr(0, dot);
}
}  // namespace

bool is_same_unit(const std::string& one, const std::string& other) {
  return _stricmp(without_extension(one).c_str(), without_extension(other).c_str()) == 0;
}

int find_unit(const std::vector<std::string>& units, const std::string& unit) {
  for (int at = 0; at < static_cast<int>(units.size()); ++at) {
    if (is_same_unit(units[at], unit)) return at;
  }
  return -1;
}

std::string race_folder_of(const std::string& hero_path) {
  const std::size_t from = hero_path.find("\\race_");
  if (from == std::string::npos) return std::string();
  const std::size_t to = hero_path.find('\\', from + 1);
  if (to == std::string::npos) return std::string();
  return hero_path.substr(from + 1, to - from - 1);
}
