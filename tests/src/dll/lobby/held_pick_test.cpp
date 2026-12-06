// spec ui/lobby-gear R47-R50. Exit code = number of failed tests.
#include <cstdio>

#include "held_pick.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}
}  // namespace

int main() {
  HeldPick none;
  check(!none.is_held(), "test_r47_nothing_is_held_at_first");

  HeldPick held;
  held.hold(3);
  check(held.is_held() && held.entry() == 3, "test_r47_a_held_accept_keeps_the_entry_to_hand_the_lobby");

  HeldPick again;
  again.hold(3);
  again.hold(5);
  check(again.entry() == 5, "test_r47_a_second_hold_replaces_the_first");

  HeldPick ready;
  ready.hold(3);
  check(ready.press(GearButton::Ready) == HeldOutcome::RunAccept, "test_r48_ready_runs_the_held_accept");
  check(!ready.is_held(), "test_r48_the_hold_ends_with_the_accept");
  check(ready.press(GearButton::Ready) == HeldOutcome::Nothing, "test_r48_it_runs_once");

  HeldPick back;
  back.hold(3);
  check(back.press(GearButton::Back) == HeldOutcome::DropAccept, "test_r49_back_drops_the_held_accept");
  check(!back.is_held(), "test_r49_the_hold_ends_with_the_drop");
  check(back.press(GearButton::Ready) == HeldOutcome::Nothing, "test_r49_a_dropped_accept_never_runs");

  HeldPick idle;
  check(idle.press(GearButton::Ready) == HeldOutcome::Nothing && idle.press(GearButton::Back) == HeldOutcome::Nothing,
        "test_r48_r49_buttons_without_a_hold_do_nothing");

  HeldPick lost;
  lost.hold(3);
  check(lost.lose() == HeldOutcome::DropAccept && !lost.is_held(), "test_r50_losing_the_lobby_drops_the_held_accept");
  check(lost.lose() == HeldOutcome::Nothing, "test_r50_losing_it_twice_does_nothing");

  printf("%d failed\n", failures);
  return failures;
}
