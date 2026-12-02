#pragma once

#include <cstdint>
#include <vector>

#include "loadout_message.h"

// A made-up second player for the one-computer test (spec loadout/travel R11). Pure.
constexpr std::uint64_t kMockPlayerId = 0x4D4F434B00000001ULL;  // no profile id is this large

// Each hero of `sent` under kMockPlayerId, with only its first item.
std::vector<HeroLoadoutRecord> make_mock_heroes(const std::vector<HeroLoadoutRecord>& sent);
