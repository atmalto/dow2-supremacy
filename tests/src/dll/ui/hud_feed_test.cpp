// spec ui/match-hud R6, R8; mode/features R17. Exit code = number of failed tests.
#include <cstdio>

#include "hud_feed.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

const char* const kHead = "SUP_HUD left=2040 mine=1 theirs=2 win=-1 hold=120 rows=0";
}  // namespace

int main() {
  HudFeed feed;
  const bool read = feed.read_line(kHead);
  check(read && feed.record().left == 2040 && feed.record().mine == 1 && feed.record().theirs == 2 &&
            feed.record().win == -1 && feed.record().hold == 120 && feed.record().rows.empty(),
        "test_r1_r4_a_feed_line_is_read");
  check(!feed.read_line("SUP_WAVE 1") && !feed.read_line("SUP_HUD left=5") && !feed.read_line(nullptr) &&
            feed.record().left == 2040,
        "test_r8_other_lines_give_no_panel");

  const bool early = feed.read_line("SUP_ROW|timer|10|25|0|Cult ritual|Kill the cultists") ||
                     feed.read_line("SUP_ROW|message|20|0|0|Flank attack|\r\n");
  const bool whole = feed.read_line("SUP_HUD left=9 mine=0 theirs=0 win=-1 hold=120 rows=2\n");
  const HudRecord& two = feed.record();
  check(!early && whole && two.left == 9 && two.rows.size() == 2 && two.rows[0].kind == "timer" &&
            two.rows[0].rank == 10 && two.rows[0].value == 25 && two.rows[0].max == 0 &&
            two.rows[0].label == "Cult ritual" && two.rows[0].detail == "Kill the cultists" &&
            two.rows[1].label == "Flank attack" && two.rows[1].detail.empty(),
        "test_features_r17_rows_are_kept_until_the_head_line_completes_them");

  feed.read_line("SUP_ROW|bar|30|14|20|Enemy morale|x");
  const bool short_one = feed.read_line("SUP_HUD left=8 mine=0 theirs=0 win=-1 hold=120 rows=2");
  const bool next = feed.read_line("SUP_HUD left=7 mine=0 theirs=0 win=-1 hold=120 rows=0");
  check(!short_one && next && feed.record().left == 7 && feed.record().rows.empty(),
        "test_features_r17_an_update_missing_a_row_is_dropped");
  check(!feed.read_line("SUP_ROW|bar|30|14") &&
            !feed.read_line("SUP_HUD left=6 mine=0 theirs=0 win=-1 hold=120 rows=1"),
        "test_features_r17_a_broken_row_line_is_not_counted");

  const char* const twice_row = "SUP_ROW|bar|30|14|20|Enemy morale|x";
  const char* const twice_head = "SUP_HUD left=5 mine=0 theirs=0 win=-1 hold=120 rows=1";
  feed.read_line(twice_row);
  feed.read_line(twice_row);
  const bool once = feed.read_line(twice_head);
  feed.read_line(twice_head);
  check(once && feed.record().left == 5 && feed.record().rows.size() == 1,
        "test_features_r17_a_line_the_game_prints_twice_counts_once");

  check(is_hud_fresh(1000, 1000)&& is_hud_fresh(1000, 4000) && !is_hud_fresh(1000, 4001),
        "test_r6_numbers_expire_after_three_seconds");
  check(is_hud_fresh(0xFFFFFF00u, 0x00000100u), "test_r6_the_tick_counter_may_wrap");
  return failures;
}
