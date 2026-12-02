#include "hero_match.h"

#include <algorithm>

namespace {
std::string unit_name(const std::string& path) {
  const std::string unit = path.substr(path.rfind('\\') + 1);
  return unit.substr(0, unit.rfind(".rbf"));
}

std::size_t longest_common_run(const std::string& one, const std::string& other) {
  std::vector<std::size_t> ending(other.size() + 1, 0);
  std::size_t longest = 0;
  for (const char letter : one) {
    for (std::size_t at = other.size(); at > 0; --at) {
      ending[at] = letter == other[at - 1] ? ending[at - 1] + 1 : 0;
      longest = std::max(longest, ending[at]);
    }
  }
  return longest;
}
}  // namespace

int match_last_stand_hero(const std::string& picked_unit, const std::vector<std::string>& heroes,
                          const std::string& last_used) {
  const std::string race = race_folder_of(picked_unit);
  const std::string name = unit_name(picked_unit);
  int best = -1;
  std::size_t best_score = 0;
  for (int at = 0; !race.empty() && at < static_cast<int>(heroes.size()); ++at) {
    if (race_folder_of(heroes[at]) != race) continue;
    const std::string candidate = unit_name(heroes[at]);
    // An equal name beats any shared run, which can be no longer than the name itself.
    const std::size_t score = candidate == name ? name.size() + 1 : longest_common_run(name, candidate);
    const bool tied_last_used = score == best_score && !last_used.empty() && is_same_unit(heroes[at], last_used);
    if (best < 0 || score > best_score || tied_last_used) {
      best = at;
      best_score = score;
    }
  }
  return best;
}

SlotPickRecord match_slot_pick(const std::vector<std::string>& army_units, int picked_entry,
                               const std::vector<std::string>& heroes, const HeroMap& map) {
  SlotPickRecord pick;
  if (picked_entry < 0 || picked_entry >= static_cast<int>(army_units.size())) return pick;
  int hero = find_mapped_hero(map, army_units[picked_entry], heroes);
  if (hero < 0) hero = find_unit(heroes, army_units[picked_entry]);  // an added entry is the hero itself (R19a)
  if (hero < 0) return pick;
  const int entry = find_unit(army_units, heroes[hero]);
  if (entry < 0) return pick;
  pick.entry = entry;
  pick.hero = hero;
  return pick;
}

int match_picker_record(const std::vector<std::string>& army_units, int entry, const std::vector<std::string>& heroes,
                        const std::vector<std::string>& record_units, bool own_slot, const HeroMap& map) {
  if (!own_slot) return -1;
  const SlotPickRecord match = match_slot_pick(army_units, entry, heroes, map);
  return match.hero < 0 ? -1 : find_unit(record_units, heroes[match.hero]);
}

std::vector<int> heroes_to_add(const std::vector<std::string>& army_units, const std::vector<std::string>& heroes,
                               const HeroMap& map) {
  std::vector<int> missing;
  for (int at = 0; at < static_cast<int>(heroes.size()); ++at) {
    bool wanted = false;
    for (const std::string& unit : army_units) wanted = wanted || find_mapped_hero(map, unit, heroes) == at;
    if (wanted && find_unit(army_units, heroes[at]) < 0) missing.push_back(at);
  }
  return missing;
}

std::vector<int> heroes_of_army_folder(const std::vector<std::string>& army_units,
                                       const std::vector<std::string>& heroes) {
  std::vector<int> missing;
  const std::string race = army_units.empty() ? std::string() : race_folder_of(army_units.front());
  for (int at = 0; !race.empty() && at < static_cast<int>(heroes.size()); ++at) {
    if (race_folder_of(heroes[at]) == race && find_unit(army_units, heroes[at]) < 0) missing.push_back(at);
  }
  return missing;
}

namespace {
constexpr int kHeroButtons = 3;  // heroes_mc slot0_btn..slot2_btn in hero_selection_panel.gfx
}  // namespace

int preselectable_entry(int hero_entry, int last_picked) {
  const auto has_button = [](int entry) { return entry >= 0 && entry < kHeroButtons; };
  if (has_button(hero_entry)) return hero_entry;
  return has_button(last_picked) ? last_picked : 0;
}

int entry_sent_on_open(int preselected, int slot_entry, int army_size) {
  return slot_entry >= kHeroButtons && slot_entry < army_size ? slot_entry : preselected;
}

bool is_own_slot(const std::vector<LobbySlotRecord>& slots, std::uint64_t online_id, int slot) {
  return online_id && slot >= 0 && slot < static_cast<int>(slots.size()) && slots[slot].online_id == online_id;
}
