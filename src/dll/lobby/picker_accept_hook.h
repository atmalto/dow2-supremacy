#pragma once

// "Ready" on the lobby's "Select Hero" (spec ui/lobby-gear R4, R15).

// What the picker is about to hand the lobby.
struct PickerPickRecord {
  int army;   // race id
  int entry;  // in the army's hero list
  int slot;
};

// The entry to hand the lobby instead; the picked one to leave it.
using ChooseEntry = int (*)(const PickerPickRecord& pick);
// The game has handled the "Ready": the lobby has its hero and has not been drawn since.
using AfterAccept = void (*)();

// Returns nullptr, or why the game's "Ready" is left alone.
const char* install_picker_accept_hook(ChooseEntry choose, AfterAccept accepted);
