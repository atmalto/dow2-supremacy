#pragma once

// Gives the game's Last Stand save a file of our own (spec loadout/wargear-save R10, R11). Call once from DllMain,
// only with -supremacy. Returns nullptr, or why nothing was redirected.
const char* install_save_redirect();
