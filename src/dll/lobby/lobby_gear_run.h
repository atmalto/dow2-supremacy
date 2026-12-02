#pragma once

// New: "Select Hero" opens the matched hero's gear screen over the lobby (spec ui/lobby-gear). Menu thread, except
// prepare_lobby_gear() and is_lobby_gear_shown().

// Only for a -supremacy start. Returns nullptr, or why the menus are left stock (R29).
const char* prepare_lobby_gear();
// Once per frame.
void run_lobby_gear(bool lobby_open);
bool is_lobby_gear_shown();
