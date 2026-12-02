// spec ui/lobby-gear R4, R9-R11, R24, R25, R27, R28. Exit code = number of failed tests.
#include <cstdio>

#include "lobby_gear.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

// Frames pass until something is to be done; None if nothing ever is.
GearStep next_step(LobbyGear& gear, bool lobby_open, bool visible, int* frames = nullptr) {
  for (int frame = 1; frame <= 1000; ++frame) {
    const GearStep step = gear.tick(lobby_open, visible);
    if (step == GearStep::None) continue;
    if (frames) *frames = frame;
    return step;
  }
  return GearStep::None;
}

LobbyGear showing() {
  LobbyGear gear;
  gear.opened(true);
  return gear;
}
}  // namespace

int main() {
  LobbyGear quiet;
  check(next_step(quiet, true, false) == GearStep::None, "test_r4_nothing_happens_without_an_opening");

  LobbyGear gear = showing();
  check(gear.is_shown(), "test_r4_shown_as_soon_as_it_is_opened_with_no_frame_between");
  check(next_step(gear, true, true) == GearStep::None, "test_r4_it_stays_shown");
  check(next_step(gear, true, false) == GearStep::Closed && !gear.is_shown(),
        "test_r9_r10_r24_the_screens_own_buttons_close_it_once");
  int frames = 0;
  check(next_step(gear, true, false, &frames) == GearStep::Release && frames == LobbyGear::kReleaseFrames,
        "test_r25_data_is_released_shortly_after_closing");  check(next_step(gear, true, false) == GearStep::None, "test_r25_it_is_released_once");

  LobbyGear again = showing();
  next_step(again, true, false);
  again.opened(true);
  check(again.is_shown() && next_step(again, true, true) == GearStep::None,
        "test_r25_a_second_opening_cancels_the_pending_release");

  LobbyGear lost = showing();
  check(next_step(lost, false, true) == GearStep::Dismiss, "test_r27_a_lost_lobby_takes_the_screen_down");
  check(next_step(lost, false, false) == GearStep::Release, "test_r27_and_releases_the_data");

  LobbyGear refused;
  refused.opened(false);
  check(!refused.is_shown() && next_step(refused, true, false) == GearStep::Release,
        "test_r28_a_failed_opening_shows_nothing_and_releases");

  printf("%d failed\n", failures);
  return failures;
}
