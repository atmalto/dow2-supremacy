// spec ui/match-hud R1-R5, R7, R10, R11, R13; mode/features R17-R20. Exit code = number of failed tests.
#include <cstdio>

#include "hud_layout.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

bool says(const HudLayout& layout, const char* text) {
  for (const HudText& each : layout.texts) {
    if (each.text == text) return true;
  }
  return false;
}

int count_fills(const HudLayout& layout, unsigned long colour) {
  int count = 0;
  for (const HudFill& each : layout.fills) count += each.colour == colour ? 1 : 0;
  return count;
}

// The widest fill of `colour` below the panel's middle: the bar row's filled part.
float bar_width(const HudLayout& layout) {
  const float middle = (layout.panel.top + layout.panel.bottom) / 2;
  float width = 0;
  for (const HudFill& each : layout.fills) {
    if (each.colour == kHudTheirs && each.area.top > middle) width = each.area.right - each.area.left;
  }
  return width;
}

// The stock panel and stars sit within 0.15 heights of the screen's middle and the top 0.065 of the height.
bool covers_the_stock_widgets(const HudLayout& layout) {
  return layout.panel.top <= 3 && layout.panel.left < 640 - 0.15f * 720 && layout.panel.right > 640 + 0.15f * 720 &&
         layout.panel.bottom > 0.065f * 720 - 1 && (layout.fills.front().colour >> 24) == 0xFF;
}

// Whether a solid fill covers the pixel at (x, y).
bool is_solid_at(const HudLayout& layout, float x, float y) {
  for (const HudFill& each : layout.fills) {
    if ((each.colour >> 24) == 0xFF && contains(each.area, x, y)) return true;
  }
  return false;
}

bool has_margin_and_round_corners(const HudLayout& layout, float margin) {
  const ScreenRect& panel = layout.panel;
  return panel.top == margin && !is_solid_at(layout, panel.left + 0.5f, panel.top + 0.5f) &&
         !is_solid_at(layout, panel.right - 0.5f, panel.top + 0.5f) &&
         !is_solid_at(layout, panel.left + 0.5f, panel.bottom - 0.5f) &&
         !is_solid_at(layout, panel.right - 0.5f, panel.bottom - 0.5f) &&
         is_solid_at(layout, panel.left + 0.5f, (panel.top + panel.bottom) / 2) &&
         is_solid_at(layout, (panel.left + panel.right) / 2, panel.top + 0.5f);
}

HudRow row(const char* kind, int rank, int value, int max, const char* label, const char* detail) {
  HudRow made;
  made.kind = kind;
  made.rank = rank;
  made.value = value;
  made.max = max;
  made.label = label;
  made.detail = detail;
  return made;
}

HudRow morale(int left) { return row("bar", 30, left, 20, "Enemy morale", "10 kills until they retreat"); }

HudRecord bare_record() {
  HudRecord record;
  record.left = 2045;
  record.mine = 1;
  record.theirs = 2;
  record.hold = 120;
  return record;
}

HudRecord sample() {
  HudRecord record = bare_record();
  record.rows.push_back(morale(10));
  return record;
}

HudRecord busy() {
  HudRecord record = sample();
  record.rows.push_back(row("timer", 40, 65, 0, "Wave 2", ""));
  record.rows.push_back(row("message", 20, 0, 0, "Flank attack", ""));
  record.rows.push_back(row("timer", 10, 125, 0, "Cult ritual", "Kill the cultists"));
  return record;
}

float text_y(const HudLayout& layout, const char* text) {
  for (const HudText& each : layout.texts) {
    if (each.text == text) return each.y;
  }
  return -1;
}
}  // namespace

int main() {
  const HudLayout shown = lay_out_hud(1280, 720, sample());
  const HudLayout bare = lay_out_hud(1280, 720, bare_record());
  // Three marks: one mine, two theirs; the bar row is one more red fill.
  check(says(shown, "1") && says(shown, "2") && count_fills(bare, kHudMine) == 1 && count_fills(bare, kHudTheirs) == 2,
        "test_r1_points_are_numbers_and_marks");
  check(says(shown, "34:05"), "test_r2_time_left_reads_minutes_and_seconds");
  HudRecord winning = sample();
  winning.win = 87;
  check(says(shown, "Hold all 3 points for 120 s to win") &&
            says(lay_out_hud(1280, 720, winning), "Victory in 87 s - keep all 3 points"),
        "test_r3_the_goal_turns_into_the_countdown");
  HudRecord fuller = bare_record();
  fuller.rows.push_back(morale(20));
  check(says(shown, "Enemy morale") && says(shown, "10 kills until they retreat") &&
            bar_width(shown) * 2 - bar_width(lay_out_hud(1280, 720, fuller)) < 1.0f && bar_width(shown) > 0,
        "test_r4_the_morale_bar_follows_the_kills_left");
  check(covers_the_stock_widgets(shown) && covers_the_stock_widgets(bare),
        "test_r5_the_opaque_panel_covers_the_stock_widgets");
  const HudLayout large = lay_out_hud(2560, 1440, sample());
  check((large.panel.right - large.panel.left) == 2 * (shown.panel.right - shown.panel.left) &&
            large.panel.bottom == 2 * shown.panel.bottom,
        "test_r7_it_scales_with_the_screen_height");

  const HudLayout full = lay_out_hud(1280, 720, busy());
  check(says(full, "Cult ritual - Kill the cultists") && says(full, "2:05") && says(full, "Flank attack") &&
            says(full, "Enemy morale") && says(full, "Wave 2"),
        "test_features_r17_each_kind_of_row_is_drawn");
  check(text_y(full, "Cult ritual - Kill the cultists") < text_y(full, "Flank attack") &&
            text_y(full, "Flank attack") < text_y(full, "Enemy morale") && full.panel.bottom > shown.panel.bottom &&
            shown.panel.bottom > bare.panel.bottom,
        "test_features_r18_every_row_lowest_rank_first_and_the_height_follows");
  check(text_y(full, "Enemy morale") < text_y(full, "Wave 2"), "test_features_r18_the_fourth_row_comes_last");
  HudRecord counted = bare_record();
  counted.rows.push_back(row("counter", 5, 2, 3, "Relics", ""));
  check(says(lay_out_hud(1280, 720, counted), "Relics") && says(lay_out_hud(1280, 720, counted), "2/3"),
        "test_features_r17_a_counter_reads_value_of_total");
  check(!says(bare, "Enemy morale") && bare.panel.bottom == 3 + 96, "test_features_r20_no_rows_no_empty_area");

  const HudLayout small = lay_out_hud(1280, 720, sample(), HudView::Minimized);
  check(says(small, "1") && says(small, "2") && says(small, "34:05") && says(small, "10 kills until they retreat") &&
            bar_width(small) > 0 && !says(small, "Your points"),
        "test_r10_minimized_shows_points_time_and_morale");
  HudRecord winning_busy = busy();
  winning_busy.win = 87;
  const HudLayout small_busy = lay_out_hud(1280, 720, busy(), HudView::Minimized);
  const HudLayout small_winning = lay_out_hud(1280, 720, winning_busy, HudView::Minimized);
  check(says(small_busy, "Cult ritual 2:05") && says(small_busy, "Flank attack") &&
            says(small_busy, "10 kills until they retreat") && says(small_busy, "Wave 2 1:05") &&
            bar_width(small_busy) > 0,
        "test_features_r19_minimized_has_a_line_for_each_row");
  check(text_y(small_busy, "Cult ritual 2:05") < text_y(small_busy, "Flank attack") &&
            text_y(small_busy, "Flank attack") < text_y(small_busy, "10 kills until they retreat") &&
            text_y(small_busy, "10 kills until they retreat") < text_y(small_busy, "Wave 2 1:05") &&
            text_y(small_busy, "Wave 2 1:05") < small_busy.panel.bottom && small_busy.panel.bottom > small.panel.bottom,
        "test_features_r19_lines_go_by_rank_and_the_height_follows");
  check(says(small_winning, "Victory in 87 s") && says(small_winning, "Cult ritual 2:05") &&
            text_y(small_winning, "Victory in 87 s") < text_y(small_winning, "Cult ritual 2:05") &&
            says(lay_out_hud(1280, 720, bare_record(), HudView::Minimized), "Hold all 3 points to win"),
        "test_features_r19_the_countdown_comes_first_and_the_goal_fills_in_when_nothing_runs");
  check(small.panel.bottom * 1.8f < shown.panel.bottom && small.panel.right - small.panel.left < 300 &&
            covers_the_stock_widgets(small),
        "test_r10_minimized_is_much_smaller_and_still_covers_the_stock_widgets");
  const ScreenRect button = place_hud_button(1280, 720);
  const HudLayout peeked = lay_out_hud(1280, 720, sample(), HudView::Peeked);
  bool inside = true;
  for (const HudLayout* each : {&small, &peeked, &shown, &bare}) {
    inside = inside && button.left > each->panel.left && button.right < each->panel.right &&
             button.bottom < each->panel.bottom;
  }
  check(inside && says(small, "+") && says(peeked, "+") && says(shown, "-") &&
            peeked.panel.bottom == shown.panel.bottom,
        "test_r11_the_button_stays_at_one_spot_inside_every_view");
  check(has_margin_and_round_corners(small, 3) && has_margin_and_round_corners(shown, 3) &&
            has_margin_and_round_corners(large, 6),
        "test_r13_a_small_top_margin_and_rounded_corners");
  return failures;
}
