#pragma once

// The DLL's buttons: "Play Supremacy" on the TLS gear screen and "Configure Supremacy Hero" on the skirmish lobby
// (spec ui/tls-flow R1, R4, R5). Hooks Direct3D 9 before the game makes its device; call once, early.
// Returns why it cannot, or nullptr.
const char* install_menu_buttons();
