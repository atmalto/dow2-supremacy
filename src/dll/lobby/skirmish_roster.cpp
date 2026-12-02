#include "skirmish_roster.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>

#include "code_patch.h"
#include "dll_log.h"
#include "hero_map_file.h"
#include "hero_match.h"
#include "last_stand_memory.h"

namespace {
// DOW2.exe, never relocated.
using CopyEntry = void(__stdcall*)(void* to, const void* from);
using GrowAndAppend = void(__thiscall*)(void* list, void* at, const void* entry);
const auto copy_entry = reinterpret_cast<CopyEntry>(0x4472E7);
const auto grow_and_append = reinterpret_cast<GrowAndAppend>(0x44A8A6);
const auto selected_tls_hero = reinterpret_cast<int(__cdecl*)()>(0x48A55D);
const unsigned char kCopyCode[] = {0xB8, 0xB5, 0x70, 0xEC, 0x00, 0xE8};
const unsigned char kGrowCode[] = {0xB8, 0xC6, 0xD8, 0xED, 0x00, 0xE8};
const unsigned char kSelectedCode[] = {0x55, 0x8B, 0xEC, 0xA1, 0x7C, 0x56, 0x33, 0x01};

// Where "Select Hero" tells its screen which entry to preselect; the entry is at [esp+0Ch] there.
unsigned char* const kPreselect = reinterpret_cast<unsigned char*>(0x4896DC);
const unsigned char kPreselectCode[] = {0xF2, 0x0F, 0x2A, 0x44, 0x24, 0x0C};

// A property bag group holds {tag, object} pairs; a bag's tag is the address that identifies its class.
constexpr std::uintptr_t kRaceBag = 0x1301A94, kTuningBag = 0x1301ACC, kTuningLoad = 0x834F50;
constexpr int kBagsAt = 12, kBagCountAt = 16, kLoadedAt = 85, kRaceGroups = 4;
constexpr int kRaceIdAt = 84, kHeroListAt = 100, kPathNameAt = 112, kPathNameBytes = 256;
// A hero entry of an army list; a parsed Last Stand record holds one in the same layout.
constexpr int kEntryBytes = 2088, kRecordBytes = 2176, kEntryInRecord = 88;
constexpr int kPortrait = 36, kSidePanel = 548, kUnit = 1572, kPathBytes = 512;

struct HeroList {
  char* begin;
  char* end;
  char* capacity;
};

struct RaceRecord {
  int id;
  HeroList* heroes;
  std::uintptr_t group;
  const char* path_name;
};

void* stock_preselect = nullptr;
bool usable = false;
int picked_button = -1;

int __cdecl highlighted_entry(int hero_entry) { return preselectable_entry(hero_entry, picked_button); }

template <typename Value>
Value read(std::uintptr_t address) {
  return *reinterpret_cast<const Value*>(address);
}

template <typename Function>
Function find_export(const char* name) {
  return reinterpret_cast<Function>(GetProcAddress(GetModuleHandleA("SimEngine.dll"), name));
}

void* group_manager() {
  using Instance = void*(__stdcall*)();
  static const auto instance = find_export<Instance>("?Instance@PropertyBagGroupManager@@SGAAV1@XZ");
  return instance ? instance() : nullptr;
}

// The object of the loaded group's bag with this tag, or 0.
std::uintptr_t find_bag(std::uintptr_t group, std::uintptr_t tag) {
  if (!group || !read<unsigned char>(group + kLoadedAt)) return 0;
  const std::uintptr_t bags = read<std::uintptr_t>(group + kBagsAt);
  const int count = read<int>(group + kBagCountAt);
  for (int at = 0; bags && at < count; ++at) {
    if (read<std::uintptr_t>(bags + at * 8) == tag) return read<std::uintptr_t>(bags + at * 8 + 4);
  }
  return 0;
}

std::vector<RaceRecord> find_races() {
  using Count = unsigned(__thiscall*)(void* manager, unsigned type);
  using At = std::uintptr_t(__thiscall*)(void* manager, unsigned type, unsigned index);
  static const auto count = find_export<Count>("?GetGroupCount@PropertyBagGroupManager@@QBEII@Z");
  static const auto group_at =
      find_export<At>("?GetGroup@PropertyBagGroupManager@@QBEPBVPropertyBagGroup@@II@Z");
  std::vector<RaceRecord> races;
  void* const manager = group_manager();
  if (!manager || !count || !group_at) return races;
  const unsigned groups = count(manager, kRaceGroups);
  for (unsigned at = 0; at < groups; ++at) {
    const std::uintptr_t group = group_at(manager, kRaceGroups, at);
    const std::uintptr_t race = find_bag(group, kRaceBag);
    if (!race) continue;
    races.push_back({read<int>(race + kRaceIdAt), reinterpret_cast<HeroList*>(race + kHeroListAt), group,
                     reinterpret_cast<const char*>(race + kPathNameAt)});
  }
  return races;
}

// The hero entries the game parsed out of its Last Stand tuning; a mod's heroes are among them.
std::vector<const char*> read_parsed_heroes() {
  using ByPath = std::uintptr_t(__thiscall*)(void* manager, const char* path);
  static const auto group_by_path =
      find_export<ByPath>("?GetGroup@PropertyBagGroupManager@@QAEPBVPropertyBagGroup@@PBD@Z");
  std::vector<const char*> heroes;
  void* const manager = group_manager();
  if (!manager || !group_by_path) return heroes;
  const std::uintptr_t tuning = find_bag(group_by_path(manager, "tuning\\tuning_info"), kTuningBag);
  if (!tuning || read<std::uintptr_t>(read<std::uintptr_t>(tuning) + 8) != kTuningLoad) return heroes;
  const std::uintptr_t begin = read<std::uintptr_t>(tuning + 4);
  const std::uintptr_t end = read<std::uintptr_t>(tuning + 8);
  for (std::uintptr_t at = begin; at < end && heroes.size() < 64; at += kRecordBytes) {
    heroes.push_back(reinterpret_cast<const char*>(at + kEntryInRecord));
  }
  return heroes;
}

std::string unit_of(const char* entry) {
  return blueprint_path(*reinterpret_cast<const std::uintptr_t*>(entry + kUnit));
}

std::vector<std::string> units_of(const HeroList& list) {
  std::vector<std::string> units;
  for (const char* entry = list.begin; entry < list.end; entry += kEntryBytes) units.push_back(unit_of(entry));
  return units;
}

void append_hero(HeroList* list, const char* hero) {
  if (list->end == list->capacity) {
    grow_and_append(list, list->end, hero);
  } else {
    copy_entry(list->end, hero);
    list->end += kEntryBytes;
  }
  // Last Stand has no side panel art, so the portrait stands in for it.
  char* const added = list->end - kEntryBytes;
  strncpy_s(added + kSidePanel, kPathBytes, added + kPortrait, _TRUNCATE);
}

__declspec(naked) void on_preselect() {
  __asm {
    pushfd
    pushad
    push dword ptr [esp + 48]  // 36 bytes saved above the entry at [esp+0Ch]
    call highlighted_entry
    add esp, 4
    mov [esp + 48], eax
    popad
    popfd
    jmp stock_preselect
  }
}
}  // namespace

const char* install_skirmish_roster() {
  if (!has_code_bytes(reinterpret_cast<unsigned char*>(0x4472E7), kCopyCode, sizeof(kCopyCode))) {
    return "unexpected bytes at 0x4472E7";
  }
  if (!has_code_bytes(reinterpret_cast<unsigned char*>(0x44A8A6), kGrowCode, sizeof(kGrowCode))) {
    return "unexpected bytes at 0x44A8A6";
  }
  if (!has_code_bytes(reinterpret_cast<unsigned char*>(0x48A55D), kSelectedCode, sizeof(kSelectedCode))) {
    return "unexpected bytes at 0x48A55D";
  }
  if (!has_code_bytes(kPreselect, kPreselectCode, sizeof(kPreselectCode))) return "unexpected bytes at 0x4896DC";
  stock_preselect = make_trampoline(kPreselect, sizeof(kPreselectCode));
  if (!stock_preselect) return "no memory for the trampoline";
  // The guard first: the added entries must not exist without it.
  if (!patch_code_with_jump(kPreselect, sizeof(kPreselectCode), reinterpret_cast<const void*>(&on_preselect))) {
    return "cannot write the code";
  }
  usable = true;
  return nullptr;
}

void remember_picked_button(int entry) { picked_button = entry; }

void update_skirmish_roster() {
  if (!usable) return;
  const std::vector<RaceRecord> races = find_races();
  if (races.empty()) return;
  const std::vector<const char*> parsed = read_parsed_heroes();
  std::vector<std::string> heroes;
  for (const char* hero : parsed) heroes.push_back(unit_of(hero));
  const HeroMap& map = hero_map_beside_game();
  static bool unknown_told = false;
  if (!unknown_told && !heroes.empty()) {
    for (const std::string& unit : unknown_map_heroes(map, heroes)) {
      write_log("hero map: no Last Stand hero %s, line ignored", unit.c_str());
    }
    unknown_told = true;
  }
  for (const RaceRecord& race : races) {
    for (const int hero : heroes_to_add(units_of(*race.heroes), heroes, map)) {
      append_hero(race.heroes, parsed[hero]);
      const int at = static_cast<int>((race.heroes->end - race.heroes->begin) / kEntryBytes) - 1;
      write_log("hero list: added %s to army %d as entry %d", heroes[hero].c_str(), race.id, at);
    }
  }
}

std::vector<std::string> read_parsed_hero_units() {
  std::vector<std::string> units;
  for (const char* hero : read_parsed_heroes()) units.push_back(unit_of(hero));
  return units;
}

std::vector<int> read_race_ids() {
  std::vector<int> ids;
  for (const RaceRecord& race : find_races()) ids.push_back(race.id);
  return ids;
}

std::vector<RaceFolderRecord> read_race_folders() {
  std::vector<RaceFolderRecord> folders;
  for (const RaceRecord& race : find_races()) {
    folders.push_back({blueprint_path(race.group),
                       std::string(race.path_name, strnlen(race.path_name, kPathNameBytes))});
  }
  return folders;
}

std::vector<std::string> read_army_heroes(int race_id) {
  for (const RaceRecord& race : find_races()) {
    if (race.id == race_id) return units_of(*race.heroes);
  }
  return {};
}

HeroPickRecord pick_selected_tls_hero() {
  HeroPickRecord pick;
  if (!is_last_stand_active()) return pick;
  const std::vector<std::uintptr_t> records = read_hero_records();
  const int selected = selected_tls_hero();
  if (selected < 0 || selected >= static_cast<int>(records.size())) return pick;
  const std::string blueprint = blueprint_path(*reinterpret_cast<const std::uintptr_t*>(records[selected]));
  // Some armies' lists hold another army's heroes; the lowest race id is the hero's own army.
  std::vector<RaceRecord> races = find_races();
  std::sort(races.begin(), races.end(), [](const RaceRecord& one, const RaceRecord& two) { return one.id < two.id; });
  for (const RaceRecord& race : races) {
    const std::vector<std::string> units = units_of(*race.heroes);
    const auto found = std::find(units.begin(), units.end(), blueprint);
    if (found == units.end()) continue;
    pick.army_item = race.id;
    pick.hero_entry = static_cast<int>(found - units.begin());
    write_log("hero list: %s is army %d entry %d", blueprint.c_str(), pick.army_item, pick.hero_entry);
    return pick;
  }
  write_log("hero list: no entry for %s", blueprint.c_str());
  return pick;
}
