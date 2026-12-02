#pragma once

#include <string>
#include <vector>

// The status a Supremacy match prints for the top panel (spec ui/match-hud; mode/features R17 and its
// data-model.md). No Windows or Direct3D here.
struct HudRow {
  std::string kind;  // bar, counter, timer or message
  int rank = 0;      // lowest is drawn first
  int value = 0;     // bar: filled part; counter: now; timer: seconds
  int max = 0;       // bar: whole; counter: total
  std::string label;
  std::string detail;
};

struct HudRecord {
  int left = 0;  // seconds of match time left
  int mine = 0;  // victory points held
  int theirs = 0;
  int win = -1;  // seconds of win countdown left; -1 = none
  int hold = 0;  // seconds all points must be held
  std::vector<HudRow> rows;
};

// Gathers "SUP_ROW|..." lines until the "SUP_HUD ..." line that completes an update.
class HudFeed {
 public:
  // True when this line completes an update; one with the wrong number of rows is dropped. A row line repeated
  // at once is counted once: with -dev both print hooks see every line.
  bool read_line(const char* line);
  const HudRecord& record() const { return last; }

 private:
  std::string last_row;  // the row line before this one, empty after any other line
  std::vector<HudRow> pending;
  HudRecord last;
};

// Whether numbers received at `received` still count at `now`, both in milliseconds (R6).
bool is_hud_fresh(unsigned long received, unsigned long now);
