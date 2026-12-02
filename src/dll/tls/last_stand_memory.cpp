#include "last_stand_memory.h"
#include "skirmish_roster.h"

#include <windows.h>

namespace {
constexpr uintptr_t kLastStandManager = 0x133567C;
constexpr uintptr_t kGame = 0x1335A78;
constexpr int kEntryBytes = 168;

template <typename Value>
Value read(uintptr_t address) {
  return *reinterpret_cast<const Value*>(address);
}

uintptr_t last_stand_manager() { return read<uintptr_t>(kLastStandManager); }

uintptr_t last_stand_state() {
  const uintptr_t manager = last_stand_manager();
  return manager ? read<uintptr_t>(manager + 0x10) : 0;
}
}  // namespace

std::string blueprint_path(std::uintptr_t group) {
  using GetFilename = const char*(__thiscall*)(uintptr_t);
  static const auto get_filename = reinterpret_cast<GetFilename>(
      GetProcAddress(GetModuleHandleA("SimEngine.dll"), "?GetFilename@PropertyBagGroup@@QBEPBDXZ"));
  return group && get_filename ? get_filename(group) : "";
}

bool is_last_stand_active() {
  const uintptr_t manager = last_stand_manager();
  return manager && read<unsigned char>(manager + 0x0C) != 0;
}

std::vector<MatchPlayerRecord> read_match_players() {
  std::vector<MatchPlayerRecord> players;
  const uintptr_t game = read<uintptr_t>(kGame);
  if (!game) return players;
  const uintptr_t match = game + 280;
  const uintptr_t begin = read<uintptr_t>(match + 2064);
  const int count = read<int>(match + 2068);
  for (int at = 0; begin && at < count && at < 16; ++at) {
    const uintptr_t entry = begin + kEntryBytes * at;
    MatchPlayerRecord player;
    player.id = read<int>(entry + 156);
    player.human = is_human_player_type(read<int>(entry));  // travel R17
    player.online_id = player.human ? read<std::uint64_t>(entry + 104) : 0;
    const char* race = read<const char*>(entry + 16);
    const char* race_end = read<const char*>(entry + 20);
    if (race && race_end > race && race_end - race < 32) player.race.assign(race, race_end);
    // travel R18: +40 is the race id, +28 the entry of that army's hero list; both -1 in an empty slot.
    const int race_id = read<int>(entry + 40);
    const int hero_entry = read<int>(entry + 28);
    if (race_id >= 0 && hero_entry >= 0) {
      const std::vector<std::string> army = read_army_heroes(race_id);
      if (hero_entry < static_cast<int>(army.size())) player.hero = army[hero_entry];
    }
    players.push_back(player);
  }
  return players;
}

std::vector<std::uintptr_t> read_hero_records() {
  std::vector<std::uintptr_t> records;
  const uintptr_t state = last_stand_state();
  if (!state) return records;
  const uintptr_t begin = read<uintptr_t>(state);
  const uintptr_t end = read<uintptr_t>(state + 4);
  for (uintptr_t at = begin; at < end && records.size() < 32; at += 4) {
    records.push_back(read<uintptr_t>(at));
  }
  return records;
}

std::uintptr_t seat_record_address(int seat) {
  const uintptr_t state = last_stand_state();
  return state && seat >= 0 && seat < 8 ? state + 16 + kSeatRecordBytes * seat : 0;
}

std::string describe_match_entry(int seat) {
  const uintptr_t game = read<uintptr_t>(kGame);
  if (!game || seat < 0) return "";
  const uintptr_t begin = read<uintptr_t>(game + 280 + 2064);
  if (!begin || seat >= read<int>(game + 280 + 2068)) return "";
  static const char kHex[] = "0123456789abcdef";
  std::string text;
  for (int at = 0; at < kEntryBytes; ++at) {
    const unsigned char byte = read<unsigned char>(begin + kEntryBytes * seat + at);
    text += kHex[byte >> 4];
    text += kHex[byte & 15];
  }
  return text;
}

std::string describe_session_id() {
  return std::to_string(read<int>(0x12BD840)) + " " + std::to_string(read<int>(0x12BD844));
}
