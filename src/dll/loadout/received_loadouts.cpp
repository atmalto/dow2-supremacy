#include "received_loadouts.h"

#include "unit_path.h"

bool ReceivedLoadouts::keep(const HeroLoadoutRecord& record) {
  if (record.hero.empty()) return false;
  const std::lock_guard<std::mutex> lock(mutex_);
  for (HeroLoadoutRecord& kept : records_) {
    if (kept.player == record.player && is_same_unit(kept.hero, record.hero)) {
      kept = record;
      return true;
    }
  }
  if (records_.size() >= kLimit) return false;
  records_.push_back(record);
  return true;
}

bool ReceivedLoadouts::keep_sent(const HeroLoadoutRecord& record, std::uint64_t own_player) {
  return record.player == own_player && keep(record);
}

bool ReceivedLoadouts::find(std::uint64_t player, const std::string& hero, HeroLoadoutRecord& record) const {
  const std::lock_guard<std::mutex> lock(mutex_);
  for (const HeroLoadoutRecord& kept : records_) {
    if (kept.player == player && is_same_unit(kept.hero, hero)) {
      record = kept;
      return true;
    }
  }
  return false;
}

std::size_t ReceivedLoadouts::size() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return records_.size();
}
