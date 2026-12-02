// spec loadout/wargear-save: when a save may be forced, and which gear screen steps save.
#include <cstdio>

#include "lobby_gear.h"
#include "save_rule.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  std::printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}
}  // namespace

int main() {
  // The game's load flags: 1 save read, 2 save not read, 4 stats read, 8 stats not read.
  check(may_force_save(true, 5), "test_r7_r8_loaded_and_active_data_with_stats_may_be_saved");
  check(may_force_save(true, 6), "test_r8_a_first_save_may_be_made_when_stats_loaded");
  check(!may_force_save(false, 5), "test_r7_inactive_data_is_not_saved");
  check(!may_force_save(true, 10), "test_r8_nothing_loaded_is_not_saved");
  check(!may_force_save(true, 9), "test_r8_a_failed_stats_load_is_not_saved");
  check(!may_force_save(true, 0), "test_r8_nothing_asked_yet_is_not_saved");

  check(saves_wargear(GearStep::Closed), "test_r1_the_screens_own_buttons_save");
  check(saves_wargear(GearStep::Dismiss), "test_r1_taken_down_with_the_lobby_saves");
  check(!saves_wargear(GearStep::None), "test_r1_an_idle_frame_does_not_save");
  check(!saves_wargear(GearStep::Release), "test_r1_the_release_does_not_save");
  return failures;
}
