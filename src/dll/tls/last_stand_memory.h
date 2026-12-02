#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "seat_choice.h"

// The game's match players, hero records and seat records (DOW2.exe without relocation).
constexpr int kSeatRecordBytes = 0x58;

bool is_last_stand_active();
std::vector<MatchPlayerRecord> read_match_players();
// This computer's hero records (empty until Last Stand hero selection was opened) and one of the 8 seat records.
std::vector<std::uintptr_t> read_hero_records();
std::uintptr_t seat_record_address(int seat);
// The path of a blueprint (property bag group), "" for none.
std::string blueprint_path(std::uintptr_t group);// The seat's raw match entry as hex, and the Last Stand session id pair (seat-dll R8).
std::string describe_match_entry(int seat);
std::string describe_session_id();
