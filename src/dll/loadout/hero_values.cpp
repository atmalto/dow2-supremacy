#include "hero_values.h"

#include <cstring>

namespace {
constexpr int kSlots = 7;
constexpr int kWargearAt = 32;  // 8 bytes per slot: item pointer, a byte, the flag byte at +5
constexpr std::uint16_t kNoItem = 0xFFFF;

// The game's item id registry and its two lookups (the ids its own Last Stand messages carry).
using ItemRegistry = void*(__cdecl*)();
using IdOfItem = std::int16_t(__stdcall*)(void* registry, std::uintptr_t item);
using ItemOfId = std::uintptr_t(__stdcall*)(void* registry, int id);
const auto item_registry = reinterpret_cast<ItemRegistry>(0x4458A4);
const auto id_of_item = reinterpret_cast<IdOfItem>(0x835720);
const auto item_of_id = reinterpret_cast<ItemOfId>(0x8357E0);

template <typename Value>
Value& at(std::uintptr_t address) {
  return *reinterpret_cast<Value*>(address);
}

// This computer's record of the hero with that path, or 0.
std::uintptr_t own_record_of(const std::string& hero) {
  for (std::uintptr_t record : read_hero_records()) {
    if (blueprint_path(at<std::uintptr_t>(record)) == hero) return record;
  }
  return 0;
}
}  // namespace

std::vector<HeroLoadoutRecord> read_own_heroes(std::uint64_t player) {
  std::vector<HeroLoadoutRecord> heroes;
  const std::vector<std::uintptr_t> records = read_hero_records();
  if (records.empty()) return heroes;
  void* const registry = item_registry();
  for (std::uintptr_t record : records) {
    HeroLoadoutRecord hero;
    hero.player = player;
    hero.hero = blueprint_path(at<std::uintptr_t>(record));
    hero.value_at_4 = at<std::uint32_t>(record + 4);
    hero.value_at_8 = at<std::uint32_t>(record + 8);
    for (int slot = 0; slot < kSlots; ++slot) {
      const std::uintptr_t item = at<std::uintptr_t>(record + kWargearAt + 8 * slot);
      if (!item) continue;
      WargearRecord& wargear = hero.wargear[slot];
      wargear.id = static_cast<std::uint16_t>(id_of_item(registry, item));
      wargear.flag = at<unsigned char>(record + kWargearAt + 8 * slot + 5);
      wargear.name = blueprint_path(item);
    }
    heroes.push_back(hero);
  }
  return heroes;
}

FilledSeat::FilledSeat(int seat, const HeroLoadoutRecord& loadout) {
  const std::uintptr_t own = own_record_of(loadout.hero);
  const std::uintptr_t record = seat_record_address(seat);
  if (!own || !record) {
    refusal_ = "this computer has no record of that hero";
    return;
  }
  // Resolve every item before anything is written.
  std::uintptr_t items[kSlots] = {};
  void* const registry = item_registry();
  for (int slot = 0; slot < kSlots; ++slot) {
    const WargearRecord& wargear = loadout.wargear[slot];
    if (wargear.name.empty()) continue;
    if (wargear.id != kNoItem) items[slot] = item_of_id(registry, wargear.id);
    if (!items[slot] || blueprint_path(items[slot]) != wargear.name) {
      refusal_ = "an item id does not name the same item here";
      return;
    }
  }

  record_ = record;
  std::memcpy(saved_record_, reinterpret_cast<const void*>(record_), kSeatRecordBytes);
  at<std::uintptr_t>(record_) = at<std::uintptr_t>(own);  // the blueprint, as a pointer of this process
  at<std::uint32_t>(record_ + 4) = loadout.value_at_4;
  at<std::uint32_t>(record_ + 8) = loadout.value_at_8;
  for (int slot = 0; slot < kSlots; ++slot) {
    at<std::uintptr_t>(record_ + kWargearAt + 8 * slot) = items[slot];
    at<unsigned char>(record_ + kWargearAt + 8 * slot + 5) = items[slot] ? loadout.wargear[slot].flag : 0;
  }
}

FilledSeat::~FilledSeat() {
  if (record_) std::memcpy(reinterpret_cast<void*>(record_), saved_record_, kSeatRecordBytes);
}
