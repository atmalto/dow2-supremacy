#include "hud_feed.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
// The text without the line end the game may leave on it.
std::string without_line_end(const char* line) {
  std::string text = line;
  while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) text.pop_back();
  return text;
}

// "SUP_ROW|kind|rank|value|max|label|detail"
bool parse_row(const std::string& line, HudRow& row) {
  std::vector<std::string> fields;
  std::size_t from = 0;
  for (std::size_t at = line.find('|'); at != std::string::npos; at = line.find('|', from)) {
    fields.push_back(line.substr(from, at - from));
    from = at + 1;
  }
  fields.push_back(line.substr(from));
  if (fields.size() != 7) return false;
  row.kind = fields[1];
  row.rank = std::atoi(fields[2].c_str());
  row.value = std::atoi(fields[3].c_str());
  row.max = std::atoi(fields[4].c_str());
  row.label = fields[5];
  row.detail = fields[6];
  return true;
}
}  // namespace

bool HudFeed::read_line(const char* line) {
  if (!line) return false;
  if (std::strncmp(line, "SUP_ROW|", 8) == 0) {
    const std::string text = without_line_end(line);
    HudRow row;
    if (text != last_row && parse_row(text, row)) pending.push_back(row);
    last_row = text;
    return false;
  }
  HudRecord read;
  int rows = 0;
  const int values = std::sscanf(line, "SUP_HUD left=%d mine=%d theirs=%d win=%d hold=%d rows=%d", &read.left,
                                 &read.mine, &read.theirs, &read.win, &read.hold, &rows);
  if (values != 6) return false;
  last_row.clear();
  read.rows.swap(pending);  // the next update starts empty either way
  if (static_cast<int>(read.rows.size()) != rows) return false;
  last = read;
  return true;
}

bool is_hud_fresh(unsigned long received, unsigned long now) {
  return now - received <= 3000ul;  // unsigned, so a wrapped counter still subtracts right
}
