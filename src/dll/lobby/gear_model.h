#pragma once

// The gear screen's own hero model, loaded into a view the caller owns (spec ui/lobby-gear R43-R45).

// nullptr, or why the game's code is not the expected one.
const char* check_gear_model_code();

// Replaces the view's models with the record's hero wearing its equipped items. False when no model appeared, which
// leaves the view empty.
bool load_gear_model(void* view, int record);
