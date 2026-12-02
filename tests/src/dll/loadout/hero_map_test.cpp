// spec ui/lobby-gear R38-R42. Exit code = number of failed tests.
#include <cstdio>
#include <string>
#include <vector>

#include "hero_map.h"
#include "hero_match.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

const std::string kMek = "sbps\\core\\race_ork\\survive\\mekboy_hero";
const std::string kTyrant = "sbps\\core\\race_tyranid\\survive\\hive_tyrant_hero";
const std::string kSkTyrant = "sbps\\pvp\\race_tyranid\\heroes\\tyr_hive_tyrant";
const std::string kSkLictor = "sbps\\pvp\\race_tyranid\\heroes\\tyr_hero_lictor";
const std::vector<std::string> kHeroes = {kMek, kTyrant};
const std::vector<std::string> kArmy = {kSkTyrant, kSkLictor};
}  // namespace

int main() {
  const HeroMap parsed = parse_hero_map("\xEF\xBB\xBF# comment\r\n\r\n  " + kSkTyrant + "  =  " + kMek +
                                        "\r\nno equals sign\r\n= " + kMek + "\r\n" + kSkLictor + " =\r\n");
  check(parsed.size() == 1 && parsed[0].skirmish == kSkTyrant && parsed[0].last_stand == kMek,
        "test_r38_lines_are_pairs_and_the_rest_is_skipped");

  const HeroMap redirect = {{"SBPS\\PVP\\race_tyranid\\heroes\\tyr_hive_tyrant.rbf", kMek + ".rbf"}};
  check(find_mapped_hero(redirect, kSkTyrant, kHeroes) == 0, "test_r38_case_and_extension_do_not_matter");

  const std::vector<std::string> extended = {kSkTyrant, kSkLictor, kTyrant, kMek};
  const SlotPickRecord pick = match_slot_pick(extended, 0, kHeroes, redirect);
  check(pick.hero == 0 && pick.entry == 3, "test_r39_the_files_hero_wins_even_of_another_army");

  check(match_slot_pick(extended, 1, kHeroes, redirect).entry == -1, "test_r40_a_unit_without_a_line_is_left_alone");
  check(match_slot_pick(extended, 0, kHeroes).entry == -1, "test_r40_without_a_file_it_is_left_alone");

  const HeroMap typo = {{kSkTyrant, "sbps\\core\\race_ork\\survive\\mekbyo_hero"}};
  check(find_mapped_hero(typo, kSkTyrant, kHeroes) == -1 && match_slot_pick(extended, 0, kHeroes, typo).hero == -1,
        "test_r41_an_unparsed_hero_counts_as_no_line");
  check(unknown_map_heroes(typo, kHeroes).size() == 1 && unknown_map_heroes(redirect, kHeroes).empty(),
        "test_r41_and_is_reported");
  const HeroMap two_lines = {typo[0], {kSkTyrant, kTyrant}, {kSkTyrant, kMek}};
  check(find_mapped_hero(two_lines, kSkTyrant, kHeroes) == 1, "test_r39_the_first_line_with_a_parsed_hero_counts");

  check(heroes_to_add(kArmy, kHeroes, redirect) == std::vector<int>({0}), "test_r42_only_the_files_hero_is_added");
  check(heroes_to_add(kArmy, kHeroes).empty(), "test_r42_nothing_without_a_line");
  check(heroes_to_add(extended, kHeroes, redirect).empty(), "test_r42_not_twice");
  return failures;
}
