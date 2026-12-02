#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "hero_map.h"
#include "lobby_slots.h"
#include "unit_path.h"

// Which Last Stand hero goes with which skirmish hero (spec ui/lobby-gear R12-R21, R38-R46). No game access.
// The hero map is the only source of matches.

struct SlotPickRecord {
  int entry = -1;  // the army list's entry to put in the slot
  int hero = -1;   // the Last Stand hero it spawns, as an index into the heroes
};

// What a pick of `picked_entry` becomes: the hero `map` gives it, else itself if it is a Last Stand hero. Both -1 when
// it is to be left alone.
SlotPickRecord match_slot_pick(const std::vector<std::string>& army_units, int picked_entry,
                               const std::vector<std::string>& heroes, const HeroMap& map = {});

// The Last Stand record whose model "Select Hero" shows for an army entry, as an index into `record_units`; -1 when
// it keeps the game's own model: another's slot, no matched hero or no record of it (R43, R46).
int match_picker_record(const std::vector<std::string>& army_units, int entry, const std::vector<std::string>& heroes,
                        const std::vector<std::string>& record_units, bool own_slot, const HeroMap& map = {});

// The heroes `map` gives to the units of an army's list that the list is still missing, as indices (R42).
std::vector<int> heroes_to_add(const std::vector<std::string>& army_units, const std::vector<std::string>& heroes,
                               const HeroMap& map = {});

// Switched off (R16-R18): nothing calls these two; kept with their tests.
// The hero of the picked unit's army folder with the same unit name, else with the longest run of characters in
// common; a tie takes `last_used`, else the first. -1 when the army has none.
int match_last_stand_hero(const std::string& picked_unit, const std::vector<std::string>& heroes,
                          const std::string& last_used);
// The heroes of the army's folder, which the list's first entry names, that the list is missing.
std::vector<int> heroes_of_army_folder(const std::vector<std::string>& army_units,
                                       const std::vector<std::string>& heroes);

// The entry "Select Hero" may preselect: `hero_entry` if its screen has a button for it, else the button
// `last_picked` if there is such a button, else the first (R37). The screen has three hero buttons.
int preselectable_entry(int hero_entry, int last_picked);

// The entry the lobby is given as "Select Hero" opens: the slot's own when the screen has no button for it, else
// the preselected one (R32).
int entry_sent_on_open(int preselected, int slot_entry, int army_size);

// Whether the player in this lobby slot is the one with this identity (R34, R35).
bool is_own_slot(const std::vector<LobbySlotRecord>& slots, std::uint64_t online_id, int slot);
