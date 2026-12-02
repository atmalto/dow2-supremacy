// spec loadout/travel R2b. Exit code = number of failed tests.
#include <cstdio>
#include <string>
#include <vector>

#include "sent_heroes.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

const char* const kFarseer = "sbps\\core\\race_eldar\\survive\\farseer_hero";
const char* const kWarlock = "sbps\\core\\race_eldar\\warlock";
const char* const kMekboy = "sbps\\core\\race_ork\\survive\\mekboy_hero";

std::vector<HeroLoadoutRecord> heroes_named(const std::vector<std::string>& paths) {
  std::vector<HeroLoadoutRecord> heroes(paths.size());
  for (std::size_t at = 0; at < paths.size(); ++at) heroes[at].hero = paths[at];
  return heroes;
}

std::string names_of(const std::vector<HeroLoadoutRecord>& heroes) {
  std::string names;
  for (const HeroLoadoutRecord& hero : heroes) names += hero.hero + ";";
  return names;
}
}  // namespace

int main() {
  const std::vector<HeroLoadoutRecord> own = heroes_named({kFarseer, kMekboy, kWarlock});
  const std::string first_of_each = std::string(kFarseer) + ";" + kMekboy + ";";
  const std::string warlock_picked = std::string(kWarlock) + ";" + kMekboy + ";";

  SentHeroChoice choice;
  check(names_of(choice.choose(own)) == first_of_each, "test_r2b_without_a_pick_the_first_of_each_race_is_sent");
  choice.remember_pick(kWarlock);
  check(names_of(choice.choose(own)) == warlock_picked, "test_r2b_the_picked_hero_is_the_one_of_its_race");
  choice.remember_pick(kMekboy);
  check(names_of(choice.choose(own)) == warlock_picked, "test_r2b_a_pick_of_another_race_leaves_the_others");
  choice.remember_pick(kFarseer);
  check(names_of(choice.choose(own)) == first_of_each, "test_r2b_the_last_pick_of_a_race_wins");
  choice.remember_pick(kWarlock);
  check(names_of(choice.choose(heroes_named({kFarseer}))) == std::string(kFarseer) + ";",
        "test_r2b_a_pick_the_sender_has_no_record_of_sends_the_first");
  check(choice.choose(heroes_named({"sbps\\nothing"})).empty(), "test_r2b_a_hero_without_a_race_is_not_sent");
  return failures;
}
