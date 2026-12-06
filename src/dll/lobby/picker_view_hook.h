#pragma once

// Rebuilds the "Select Hero" screen's 3D hero view when it is filled without one (spec ui/lobby-gear R11).
// Returns why it did not hook, or nullptr.
const char* install_picker_view_hook();

// After "Back" on the gear screen: rebuilds the picker's hero view and selects the hero it holds again (R49).
void show_picker_again();

// The lobby slot the last filled "Select Hero" picks for, or -1.
int picker_slot();
