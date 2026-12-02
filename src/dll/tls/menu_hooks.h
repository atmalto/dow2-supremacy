#pragma once

#include "tls_flow.h"

// Connects the game's menus to TlsFlow (spec ui/tls-flow). Returns why nothing was hooked, or nullptr.
const char* install_menu_hooks(bool offers_old_buttons);

// For the DLL's buttons, on the game's window and render threads.
bool is_tls_gear_screen_open();
void request_skirmish_lobby();
bool is_skirmish_lobby_open();
void request_hero_configuration();
// True while the screens between the TLS and the lobby are to be hidden.
bool is_menu_covered();
// Where that covered trip is going and how much of it is done, 0 to 1 (spec ui/menu-skin R3, R4).
Destination covered_destination();
float covered_progress();
// True while clicks on the gear screen's own "Ready" are to be taken, and one such click (spec ui/tls-flow R10).
bool is_gear_ready_blocked();
void report_blocked_ready_click();
// The notice that stands for a blocked game button (spec ui/tls-flow R9, R10).
Notice open_notice();
void request_notice_close();
