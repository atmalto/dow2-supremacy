#pragma once

// Detours the function behind LastStand_GetPlayerData (spec loadout/seat-dll R2-R6). Returns why it did not,
// or nullptr when installed.
const char* install_player_data_hook();
