// spec ui/menu-skin R1, R2, R4, R7. Exit code = number of failed tests.
#include <cmath>
#include <cstdio>

#include "overlay_layout.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

bool near_to(float a, float b) { return std::fabs(a - b) < 1.0f; }
float width_of(const ScreenRect& r) { return r.right - r.left; }
float height_of(const ScreenRect& r) { return r.bottom - r.top; }
}  // namespace

int main() {
  const ScreenRect narrow = {100, 0, 100 + 408, 116};
  const ScreenRect wide = {100, 0, 100 + 800, 116};
  const auto small = lay_out_button(narrow);
  const auto large = lay_out_button(wide);
  check(near_to(width_of(small[0].screen), width_of(large[0].screen)) &&
            near_to(width_of(small[2].screen), width_of(large[2].screen)) &&
            width_of(large[1].screen) > width_of(small[1].screen),
        "test_r1_only_the_middle_stretches");
  check(large[0].screen.left == wide.left && large[0].screen.right == large[1].screen.left &&
            large[1].screen.right == large[2].screen.left && large[2].screen.right == wide.right,
        "test_r1_the_three_slices_fill_the_button_without_gaps");
  check(large[0].texture.left == 0.0f && large[2].texture.right == 1.0f &&
            large[0].texture.right == large[1].texture.left && large[1].texture.right == large[2].texture.left,
        "test_r1_the_slices_use_the_whole_texture_once");

  check(contains(wide, 101, 1) && !contains(wide, 99, 1) && !contains(wide, 101, 117),
        "test_r2_the_cursor_is_on_the_button_only_inside_it");

  const ScreenRect at_1440 = place_button(2560, 1440, 0.5f);
  const ScreenRect at_720 = place_button(1280, 720, 0.5f);
  check(near_to(width_of(at_1440), 2 * width_of(at_720)) && near_to(height_of(at_1440), 2 * height_of(at_720)) &&
            near_to((at_1440.left + at_1440.right) / 2, 1280) && at_1440.bottom <= 1440,
        "test_r7_a_button_keeps_its_place_and_proportion");

  const LoadingLayout empty = lay_out_loading(2560, 1440, 0.0f);
  const LoadingLayout half = lay_out_loading(2560, 1440, 0.5f);
  const LoadingLayout full = lay_out_loading(2560, 1440, 1.5f);
  check(width_of(empty.fill.screen) == 0.0f && near_to(width_of(half.fill.screen), width_of(half.track.screen) / 2) &&
            near_to(width_of(full.fill.screen), width_of(full.track.screen)),
        "test_r4_the_fill_follows_the_progress_and_stops_at_full");
  check(half.fill.texture.right == 0.5f && full.fill.texture.right == 1.0f,
        "test_r4_the_fill_shows_that_much_of_the_strip");
  const LoadingLayout smaller = lay_out_loading(1280, 720, 0.5f);
  check(near_to(width_of(half.track.screen), 2 * width_of(smaller.track.screen)) &&
            half.title_centre_y < half.track.screen.top,
        "test_r7_the_bar_scales_and_sits_under_the_title");

  const NoticeLayout notice = lay_out_notice(2560, 1440);
  check(near_to((notice.panel.left + notice.panel.right) / 2, 1280) &&
            near_to((notice.panel.top + notice.panel.bottom) / 2, 720) &&
            contains(notice.panel, notice.close.left, notice.close.top) &&
            contains(notice.panel, notice.close.right - 1, notice.close.bottom - 1) &&
            notice.text_centre_y + notice.text_height / 2 < notice.close.top,
        "test_r9_the_close_button_sits_in_the_middle_panel_under_the_sentence");
  const NoticeLayout half_size = lay_out_notice(1280, 720);
  const NoticeLayout boxy = lay_out_notice(1024, 768);
  check(near_to(width_of(notice.panel), 2 * width_of(half_size.panel)) && boxy.panel.left > 0 &&
            boxy.panel.right < 1024,
        "test_r7_the_notice_scales_and_stays_on_screen");

  printf("%d failed\n", failures);
  // The stock "Ready" as drawn in a 1283x719 window (picture of 2026-11-27): 893-1117 across, 655-700 down.
  const ScreenRect ready = place_stock_ready(1283, 719);
  check(contains(ready, 895, 657) && contains(ready, 1115, 698) && !contains(ready, 850, 680) &&
            ready.right < 1283 && ready.left > place_button(1283, 719, 0.5f).right,
        "test_r10_the_blocked_area_is_the_stock_ready_button");
  return failures;
}
