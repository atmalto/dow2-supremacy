#pragma once

// The game side of the gear screen over the lobby (spec ui/lobby-gear, data-model.md). Menu thread only.

// Why the gear screen cannot be used with this game build, or nullptr.
const char* check_gear_screen_code();

// Whether the game has loaded the player's Last Stand data, active or not. Activates nothing.
bool is_last_stand_data_loaded();
// Activates the Last Stand data if it is not. False while the game has not loaded the player's data.
bool activate_last_stand_data();
// Deactivates it, only if activate_last_stand_data() did the activating.
void release_last_stand_data();
// Whether the game has loaded the data but built no hero records yet (spec loadout/travel R12).
bool needs_hero_records();
// Builds them: activates and deactivates in one go. False if there are none afterwards.
bool load_hero_records();
// Makes data this DLL activated read as inactive until restore_activated_data(). False if there is none.
bool hide_activated_data();
void restore_activated_data();

// Fills the screen with a hero record's index and shows it in place of the lobby. False if a screen is missing.
bool show_gear_screen(int hero_index);
bool is_gear_screen_visible();
// Takes the screen down and shows the game's forms again, for when its own buttons were not used.
void hide_gear_screen();
