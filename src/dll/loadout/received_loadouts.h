#pragma once

#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

#include "loadout_message.h"

// The newest loadout received per player and hero (spec loadout/travel R3). Safe to use from two threads.
class ReceivedLoadouts {
 public:
  static constexpr std::size_t kLimit = 256;

  // False if the record names no hero or there is no room.
  bool keep(const HeroLoadoutRecord& record);
  // Keeps a hero this computer sends, if it goes out under its own identity: the game does not hand the message
  // back once another player is in the session (R16).
  bool keep_sent(const HeroLoadoutRecord& record, std::uint64_t own_player);
  bool find(std::uint64_t player, const std::string& hero, HeroLoadoutRecord& record) const;
  std::size_t size() const;

 private:
  mutable std::mutex mutex_;
  std::vector<HeroLoadoutRecord> records_;
};
