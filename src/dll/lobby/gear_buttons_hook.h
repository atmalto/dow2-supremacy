#pragma once

#include "held_pick.h"

// The gear screen's own "Ready" and "Back" (spec ui/lobby-gear R48, R49).

// Called after the game's handler of the button ran. Menu thread.
using GearButtonPressed = void (*)(GearButton button);

// Returns nullptr, or why the buttons are left alone.
const char* install_gear_buttons_hook(GearButtonPressed pressed);
