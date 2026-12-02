#include "launch_option.h"

#include <cstring>

bool has_launch_option(const std::string& command_line, const std::string& option) {
  std::string word;
  bool quoted = false;
  int words = 0;
  for (std::size_t at = 0; at <= command_line.size(); ++at) {
    const char next = at < command_line.size() ? command_line[at] : '\0';
    if (next == '"') {
      quoted = !quoted;
    } else if (next && (quoted || (next != ' ' && next != '\t'))) {
      word += next;
    } else if (!word.empty()) {
      if (words++ && _stricmp(word.c_str(), option.c_str()) == 0) return true;
      word.clear();
    }
  }
  return false;
}
