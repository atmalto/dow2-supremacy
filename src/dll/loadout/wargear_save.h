#pragma once

// Keeps Last Stand wargear between game runs with the game's own save (spec loadout/wargear-save).

// Prepares the game's save writer for a forced save; call once, early. Returns why it cannot, or nullptr.
const char* install_wargear_save();
// Makes the game write LastStand.sav now, with or without experience (R1, R2). Logs what happened.
void save_wargear();
