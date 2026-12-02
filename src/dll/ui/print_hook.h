#pragma once

#include "hud_feed.h"

// Reads the script's SUP_HUD lines where the game prints them (spec ui/match-hud). Handlers whose code differs are
// left alone and logged.
void install_print_hook();
// The numbers last printed, copied into `record`; false when there are none or they are stale (R6, R8).
bool read_live_hud(HudRecord& record);
