#pragma once

#include <cstring>

// Which user data file the game's request goes to under -supremacy (spec loadout/wargear-save R10, R11).
constexpr char kStockSave[] = "LastStand.sav";
constexpr char kOwnSave[] = "supremacyTLS.sav";

inline const char* save_to_write(const char* asked) { return std::strcmp(asked, kStockSave) == 0 ? kOwnSave : asked; }

inline const char* save_to_read(const char* asked, bool own_exists) { return own_exists ? save_to_write(asked) : asked; }
