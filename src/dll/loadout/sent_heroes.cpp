// Switched off (spec loadout/travel R2b, ui/lobby-gear R16-R18): nothing calls it; kept with its tests.
#include "sent_heroes.h"

#include "unit_path.h"

void SentHeroChoice::remember_pick(const std::string& blueprint) {
  const std::string race = race_folder_of(blueprint);
  if (race.empty()) return;
  const std::lock_guard<std::mutex> lock(mutex_);
  picked_[race] = blueprint;
}

std::string SentHeroChoice::picked_for(const std::string& race_folder) const {
  const std::lock_guard<std::mutex> lock(mutex_);
  const auto picked = picked_.find(race_folder);
  return picked == picked_.end() ? std::string() : picked->second;
}

std::vector<HeroLoadoutRecord> SentHeroChoice::choose(const std::vector<HeroLoadoutRecord>& heroes) const {
  const std::lock_guard<std::mutex> lock(mutex_);
  std::vector<HeroLoadoutRecord> chosen;
  std::map<std::string, std::size_t> place;  // race folder -> index in chosen
  for (const HeroLoadoutRecord& hero : heroes) {
    const std::string race = race_folder_of(hero.hero);
    if (race.empty()) continue;
    const auto at = place.find(race);
    if (at == place.end()) {
      place[race] = chosen.size();
      chosen.push_back(hero);
      continue;
    }
    const auto picked = picked_.find(race);
    if (picked != picked_.end() && picked->second == hero.hero) chosen[at->second] = hero;
  }
  return chosen;
}

SentHeroChoice& sent_hero_choice() {
  static SentHeroChoice choice;
  return choice;
}
