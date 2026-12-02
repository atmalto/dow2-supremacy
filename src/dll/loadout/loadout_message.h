#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

// One wargear slot: the game's own item id, the slot's flag byte, and the item's blueprint path to check the id with.
struct WargearRecord {
  std::uint16_t id = 0xFFFF;   // 0xFFFF for an empty slot
  std::uint8_t flag = 0;
  std::string name;            // "" for an empty slot
};

// One hero of one player as it travels between computers (spec loadout/travel R2, R3). Pure.
struct HeroLoadoutRecord {
  std::uint64_t player = 0;              // the identity the match player list holds
  std::uint32_t value_at_4 = 0;          // the hero record's numbers, copied as bits
  std::uint32_t value_at_8 = 0;
  std::string hero;                      // blueprint path
  std::array<WargearRecord, 7> wargear;
};

// The message bytes, or "" if the record does not fit the format.
std::string encode_loadout(const HeroLoadoutRecord& record);

// False, leaving `record` alone, for anything that is not exactly one well-formed message.
bool decode_loadout(const void* bytes, std::size_t length, HeroLoadoutRecord& record);
