#pragma once

// Redirects the picker's calls that load its hero model (spec ui/lobby-gear R43-R46).

// Loads another model into the picker's view for this army entry; false to let the game load its own.
using ShowPickerModel = bool (*)(void* view, int army, int entry);

// nullptr, or why nothing was redirected.
const char* install_picker_model_hook(ShowPickerModel show);
