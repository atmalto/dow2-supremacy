#pragma once

#include <cstdint>
#include <vector>

#include "last_stand_memory.h"
#include "loadout_message.h"

// Hero records as values that travel, and back into a seat record (spec loadout/travel R2, R2a, R4).
// Items use the game's own ids.
std::vector<HeroLoadoutRecord> read_own_heroes(std::uint64_t player);

// Fills a seat record from the values; the destructor puts the record back. Nothing is written when refused.
class FilledSeat {
 public:
  FilledSeat(int seat, const HeroLoadoutRecord& loadout);
  ~FilledSeat();
  FilledSeat(const FilledSeat&) = delete;
  FilledSeat& operator=(const FilledSeat&) = delete;

  const char* refusal() const { return refusal_; }

 private:
  std::uintptr_t record_ = 0;  // 0 while nothing was written
  unsigned char saved_record_[kSeatRecordBytes];
  const char* refusal_ = nullptr;
};
