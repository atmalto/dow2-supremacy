#pragma once

#include "received_loadouts.h"

// The DLL's own message on the game's session layer (spec loadout/travel R1, R3, R5, R6): after each of the game's
// lobby sends this player's heroes are broadcast, and what arrives on our key is kept.
// Returns why it did not hook, or nullptr.
const char* install_session_channel();

const ReceivedLoadouts& received_loadouts();

// This computer's player identity as messages carry it, or 0.
std::uint64_t local_online_id();
// Sends this player's heroes again to the session last sent to (spec ui/lobby-gear R4). Only while its lobby is up.
void resend_own_heroes();
