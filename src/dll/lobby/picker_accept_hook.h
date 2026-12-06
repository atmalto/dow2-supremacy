#pragma once

#include "held_pick.h"

// "Ready" on the lobby's "Select Hero" (spec ui/lobby-gear R4, R15, R47-R50).

// What the picker is about to hand the lobby.
struct PickerPickRecord {
  int army;   // race id
  int entry;  // in the army's hero list
  int slot;
};

// The entry to hand the lobby instead; the picked one to leave it.
using ChooseEntry = int (*)(const PickerPickRecord& pick);
// Shows the gear screen for the pick just chosen. False: there is none, the game's "Ready" runs at once.
using OpenGear = bool (*)();

// Returns nullptr, or why the game's "Ready" is left alone.
const char* install_picker_accept_hook(ChooseEntry choose, OpenGear open_gear);

// A gear screen button was used: "Ready" gives the held pick to the lobby, "Back" drops it (R48, R49).
HeldOutcome press_held_accept(GearButton button);
// The lobby is gone (R50).
HeldOutcome lose_held_accept();
bool is_accept_held();
