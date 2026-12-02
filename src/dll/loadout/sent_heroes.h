#pragma once

#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "loadout_message.h"

// Switched off (spec loadout/travel R2b): one hero per race was chosen to be sent. Safe to use from two threads.
class SentHeroChoice {
 public:
  void remember_pick(const std::string& blueprint);
  // The last picked blueprint of a race folder, or "".
  std::string picked_for(const std::string& race_folder) const;
  // The last picked hero of each race, else its first one; heroes without a race are left out.
  std::vector<HeroLoadoutRecord> choose(const std::vector<HeroLoadoutRecord>& heroes) const;

 private:
  mutable std::mutex mutex_;
  std::map<std::string, std::string> picked_;  // race folder -> hero blueprint
};

// The one the menu writes and the session reads.
SentHeroChoice& sent_hero_choice();
