#pragma once

// While the game checks the lobby's setup (which decides whether "Start Skirmish" is usable), Last Stand data this DLL
// activated reads as inactive, so the lobby is checked as a skirmish (spec ui/lobby-gear R31).
// Returns nullptr, or why the game code was left alone.
const char* install_setup_check_hook();
