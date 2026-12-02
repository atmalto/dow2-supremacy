#include "roster_watch.h"

#include <windows.h>

#include <string>
#include <vector>

#include "dll_log.h"
#include "last_stand_memory.h"

namespace {
void read_roster(std::vector<std::string>& lines) {
  lines.push_back("session " + describe_session_id());
  const std::vector<MatchPlayerRecord> players = read_match_players();
  for (size_t seat = 0; seat < players.size(); ++seat) {
    const std::string entry = describe_match_entry(static_cast<int>(seat));
    if (entry.compare(0, 8, "07000000") == 0) continue;   // an empty slot
    lines.push_back("seat " + std::to_string(seat) + " id " + std::to_string(players[seat].id) + " " +
                    players[seat].race + " hero " + players[seat].hero + " entry " + entry);
  }
}

// The game may free the list while it is read from this thread.
bool try_read_roster(std::vector<std::string>& lines) {
  __try {
    read_roster(lines);
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}
}  // namespace

void watch_roster() {
  std::vector<std::string> last;
  for (;;) {
    Sleep(1000);
    std::vector<std::string> now;
    if (!try_read_roster(now) || now == last) continue;
    last = now;
    for (const std::string& line : now) write_log("roster: %s", line.c_str());
  }
}
