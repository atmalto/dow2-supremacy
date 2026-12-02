#pragma once

#include "picker_accept_hook.h"

// Opening "Select Hero" sends its preselected hero to the lobby. `choose` gets that pick and returns the entry to
// send instead (spec ui/lobby-gear R32).
using ChooseOnOpen = int (*)(const PickerPickRecord& preselected);

// Returns why it did not hook, or nullptr.
const char* install_picker_open_hook(ChooseOnOpen choose);
