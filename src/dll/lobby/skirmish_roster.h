#pragma once

#include <string>
#include <vector>

#include "seat_choice.h"
#include "tls_flow.h"

// The skirmish armies' hero lists as the game holds them. The game's own parsed Last Stand heroes are added to
// their armies' lists, read at run time: no hero is named here (spec ui/lobby-gear R20, R21; tls/hero-flow).

// Checks the game code used and installs the preselect guard. Returns nullptr, or why nothing will be added.
const char* install_skirmish_roster();

// The hero button accepted with "Ready" that became an added hero; "Select Hero" highlights it again (R37).
void remember_picked_button(int entry);

// Call once per frame on the menu thread: adds the heroes a list is still missing, once the game has both.
void update_skirmish_roster();

// The unit blueprint paths of the parsed Last Stand heroes, in the game's order. Needs no activation.
std::vector<std::string> read_parsed_hero_units();

// The unit blueprint paths of the army's hero list, by the army's race id (what the picker holds).
std::vector<std::string> read_army_heroes(int race_id);

// The race numbers of the game's data (spec lobby/saved-race).
std::vector<int> read_race_ids();

// Every race of the game's data with its path_name (spec loadout/travel R18).
std::vector<RaceFolderRecord> read_race_folders();

// What "Select Hero" has to select for the hero chosen in Last Stand's hero selection (Old).
HeroPickRecord pick_selected_tls_hero();
