// spec ui/match-hud R11, R12. Exit code = number of failed tests.
#include <cstdio>

#include "hud_toggle.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

const ScreenRect button = {100, 10, 120, 30};

bool click(HudToggle& toggle, float x, float y) {
  const bool pressed = toggle.press(x, y, button);
  const bool released = toggle.release(x, y, button);
  return pressed && released;
}
}  // namespace

int main() {
  HudToggle pointing;
  check(!pointing.is_peeked(0, 0, button) && !pointing.is_kept_expanded(), "test_r10_it_starts_minimized");
  check(pointing.is_peeked(110, 20, button) && !pointing.is_peeked(200, 20, button) && !pointing.is_kept_expanded(),
        "test_r11_pointing_shows_it_only_while_on_the_button");

  HudToggle clicked;
  check(click(clicked, 110, 20) && clicked.is_kept_expanded(), "test_r11_a_click_keeps_it_expanded");
  clicked.is_peeked(300, 300, button);
  check(clicked.is_kept_expanded(), "test_r12_the_choice_stays_when_the_cursor_leaves");
  check(click(clicked, 110, 20) && !clicked.is_kept_expanded() && !clicked.is_peeked(110, 20, button),
        "test_r11_a_second_click_minimizes_even_under_the_cursor");
  clicked.is_peeked(300, 300, button);
  check(clicked.is_peeked(110, 20, button), "test_r11_pointing_works_again_after_the_cursor_left");

  HudToggle elsewhere;
  check(!elsewhere.press(300, 300, button) && !elsewhere.release(300, 300, button),
        "test_r11_other_clicks_reach_the_game");
  check(!elsewhere.release(110, 20, button) && !elsewhere.is_kept_expanded(),
        "test_r11_a_drag_ending_on_the_button_stays_the_games");
  check(elsewhere.press(110, 20, button) && elsewhere.release(300, 300, button) && !elsewhere.is_kept_expanded(),
        "test_r11_leaving_before_the_release_cancels_the_click");
  return failures;
}
