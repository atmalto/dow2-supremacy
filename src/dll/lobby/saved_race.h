#pragma once

// Replaces a saved army the running game does not offer, as the game reads it (spec lobby/saved-race).
// Call once from DllMain. Returns nullptr, or why nothing was patched.
const char* install_saved_race();
