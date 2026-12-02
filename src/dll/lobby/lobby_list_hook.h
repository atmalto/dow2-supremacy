#pragma once

// While the lobby draws its player list, Last Stand data this DLL activated reads as inactive, so each slot shows its
// own army and hero, not the Last Stand hero with the same entry number (spec ui/lobby-gear R33).
// Returns nullptr, or why the game code was left alone.
const char* install_lobby_list_hook();
