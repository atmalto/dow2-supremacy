#pragma once

// The DLL's own log in the game's Logfiles folder (spec loadout/seat-dll R6). Restarted by start_log.
void start_log();
void write_log(const char* format, ...);
// True while the file supremacy_loopback.txt is in the log's folder (spec loadout/travel R8, one-client test).
bool is_loopback_test_on();
// True while supremacy_mock_player.txt is there (spec loadout/travel R11).
bool is_mock_player_test_on();
// True while supremacy_joiner_test.txt is there (spec loadout/travel R9).
bool is_joiner_test_on();
