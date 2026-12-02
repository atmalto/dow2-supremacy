// spec lobby/saved-race: which army to use for the saved one.
#include <cstdio>

#include "army_rule.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  std::printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}
}  // namespace

int main() {
  // The numbers read in the running games: ids, tau, necron, eldar.
  const ArmyListRecord regular = {{0, 1, 2, 3, 4, 5, 6, 7}, 6, 7, 1};
  const ArmyListRecord elite = {{0, 1, 2, 3, 4, 5, 6, 7, 8}, 255, 255, 1};

  check(army_for_saved(6, regular) == 1, "test_r1_a_saved_tau_becomes_eldar");
  check(army_for_saved(7, regular) == 1, "test_r1_a_saved_necron_becomes_eldar");
  check(army_for_saved(8, regular) == 1, "test_r2_a_number_no_race_has_becomes_eldar");
  check(army_for_saved(0, regular) == 0, "test_r3_an_offered_army_is_kept");
  check(army_for_saved(6, elite) == 6, "test_r3_elite_keeps_its_tau");
  check(army_for_saved(8, elite) == 8, "test_r3_elite_keeps_its_necron");
  check(army_for_saved(-1, regular) == -1, "test_r4_nothing_saved_stays");
  check(army_for_saved(6, ArmyListRecord{{}, 6, 7, 1}) == 6, "test_r4_unread_races_change_nothing");
  check(army_for_saved(6, ArmyListRecord{{0, 6}, 6, 7, 1}) == 6, "test_r4_no_eldar_to_fall_back_on_changes_nothing");
  return failures;
}
