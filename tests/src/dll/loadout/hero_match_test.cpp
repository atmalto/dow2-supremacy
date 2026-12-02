// spec ui/lobby-gear R6, R15-R21, R42, R43, R46. Exit code = number of failed tests.
// match_last_stand_hero is switched off (R16-R18): nothing calls it; its tests keep it working.
#include <cstdio>
#include <string>
#include <vector>

#include "hero_match.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

std::string ls(const char* army, const char* unit) {
  return std::string("sbps\\core\\race_") + army + "\\survive\\" + unit;
}
std::string sk(const char* army, const char* unit) {
  return std::string("sbps\\pvp\\race_") + army + "\\heroes\\" + unit;
}

const std::string kFarseer = ls("eldar", "farseer_hero");
const std::string kWarlock = "sbps\\core\\race_eldar\\warlock";
const std::string kMek = ls("ork", "mekboy_hero");
const std::string kSorcerer = ls("chaos", "chaos_sorcerer_hero");
const std::string kCaptain = ls("marine", "tactical_marine_hero");
const std::string kTau = ls("tau", "commander_hero");
const std::vector<std::string> kHeroes = {kFarseer, kMek, kSorcerer, kCaptain, kTau, kWarlock};
}  // namespace

int main() {
  check(match_last_stand_hero(sk("eldar", "eld_warlock"), kHeroes, "") == 5,
        "test_r12_the_warlock_gets_the_warlock");
  check(match_last_stand_hero(sk("eldar", "eld_farseer"), kHeroes, "") == 0, "test_r12_the_farseer_the_farseer");
  check(match_last_stand_hero(sk("chaos", "csm_chaos_lord"), kHeroes, "") == 2,
        "test_r13_a_hero_without_a_namesake_gets_the_armys_hero");
  check(match_last_stand_hero(sk("marine", "sm_apothecary"), kHeroes, "") == 3,
        "test_r13_also_with_no_shared_word");
  check(match_last_stand_hero(sk("ork", "ork_hero_mekboy"), kHeroes, kWarlock) == 1,
        "test_r16_only_the_picked_army_is_considered");
  check(match_last_stand_hero(kWarlock + ".rbf", kHeroes, "") == 5, "test_r17_an_equal_name_wins");
  check(match_last_stand_hero(sk("eldar", "eld_warp_spider"), kHeroes, "") == 5,
        "test_r17_else_the_longest_shared_run");
  const std::vector<std::string> twins = {ls("ork", "boss_a"), ls("ork", "boss_b")};
  check(match_last_stand_hero(sk("ork", "ork_boss"), twins, "") == 0, "test_r18_a_tie_takes_the_first");
  check(match_last_stand_hero(sk("ork", "ork_boss"), twins, twins[1]) == 1, "test_r18_or_the_one_last_used");
  check(match_last_stand_hero(sk("necron", "overlord"), kHeroes, "") == -1 &&
            match_last_stand_hero("", kHeroes, "") == -1 && match_last_stand_hero(sk("ork", "x"), {}, "") == -1,
        "test_r19_no_hero_for_the_army_no_match");

  const std::vector<std::string> eldar = {sk("eldar", "eld_warlock"), sk("eldar", "eld_warp_spider"),
                                          sk("eldar", "eld_farseer"), kFarseer, kWarlock};
  const HeroMap lines = {{eldar[0], kWarlock}, {eldar[2], kFarseer}};
  SlotPickRecord pick = match_slot_pick(eldar, 0, kHeroes, lines);
  check(pick.hero == 5 && pick.entry == 4, "test_r15_the_slot_gets_the_files_heros_entry");
  pick = match_slot_pick(eldar, 3, kHeroes);
  check(pick.hero == 0 && pick.entry == 3, "test_r19a_a_last_stand_entry_is_itself_without_a_line");
  check(match_slot_pick(eldar, 1, kHeroes, lines).entry == -1,
        "test_r19_a_pick_without_a_line_is_left_alone_though_its_army_has_heroes");
  check(match_slot_pick(eldar, 9, kHeroes, lines).entry == -1 && match_slot_pick(eldar, -1, kHeroes, lines).entry == -1,
        "test_r19_a_pick_outside_the_list_is_left_alone");
  check(match_slot_pick({sk("eldar", "eld_farseer")}, 0, kHeroes, lines).entry == -1,
        "test_r19_a_hero_the_list_does_not_hold_is_not_selected");

  const std::vector<std::string> stock_eldar = {eldar[0], eldar[1], eldar[2]};
  check(heroes_to_add(stock_eldar, kHeroes, lines) == std::vector<int>({0, 5}),
        "test_r42_the_files_heroes_are_added_in_the_games_order");
  check(heroes_to_add(stock_eldar, kHeroes).empty(), "test_r42_no_hero_is_added_for_its_folder");
  check(heroes_to_add(eldar, kHeroes, lines).empty(), "test_r42_nothing_is_added_twice");
  const std::vector<std::string> necron_list = {sk("imperial_guard", "ig_commander")};
  check(heroes_to_add(necron_list, kHeroes, lines).empty() && heroes_to_add({}, kHeroes, lines).empty(),
        "test_r21_heroes_of_an_army_without_skirmish_heroes_are_not_added");
  check(heroes_of_army_folder(stock_eldar, kHeroes) == std::vector<int>({0, 5}) &&
            heroes_of_army_folder(eldar, kHeroes).empty() && heroes_of_army_folder({}, kHeroes).empty(),
        "test_r16_switched_off_folder_rule_still_answers");

  check(preselectable_entry(3, 2) == 2 && preselectable_entry(4, 1) == 1,
        "test_r37_an_added_hero_highlights_the_last_picked_button");
  check(preselectable_entry(1, 2) == 1 && preselectable_entry(0, 2) == 0,
        "test_r37_a_stock_hero_highlights_itself");
  check(preselectable_entry(3, 3) == 0 && preselectable_entry(3, 255) == 0,
        "test_r37_a_button_the_screen_lacks_is_not_highlighted");
  check(preselectable_entry(0, -1) == 0 && preselectable_entry(2, -1) == 2 && preselectable_entry(3, -1) == 0 &&
            preselectable_entry(255, -1) == 0 && preselectable_entry(-1, -1) == 0,
        "test_r30_an_entry_without_a_button_is_never_preselected");

  check(entry_sent_on_open(0, 3, 4) == 3 && entry_sent_on_open(2, 4, 5) == 4,
        "test_r32_opening_the_picker_keeps_the_added_hero");
  check(entry_sent_on_open(1, 2, 4) == 1 && entry_sent_on_open(1, 0, 3) == 1,
        "test_r32_a_stock_slot_hero_opens_as_stock");
  check(entry_sent_on_open(0, 4, 4) == 0 && entry_sent_on_open(0, -1, 4) == 0 && entry_sent_on_open(0, 3, 0) == 0,
        "test_r32_an_entry_the_army_lacks_is_not_kept");

  const std::uint64_t none = ~0ull;
  const std::vector<LobbySlotRecord> joined = {{11, 2}, {none, 0}, {none, 0}, {none, 0}, {22, 3}, {none, 0}};
  check(is_own_slot(joined, 22, 4), "test_r34_a_joined_players_slot_is_own");
  check(!is_own_slot(joined, 22, 0) && !is_own_slot(joined, 22, 1), "test_r6_only_the_own_slot_counts");
  check(!is_own_slot(joined, 99, 0) && !is_own_slot(joined, 0, 4) && !is_own_slot({}, 22, 0),
        "test_r35_without_an_identity_or_setup_no_slot");
  check(!is_own_slot(joined, 22, -1) && !is_own_slot(joined, 22, 6), "test_r35_a_slot_out_of_range");

  // The records are the Last Stand heroes in the game's own order, which need not be the parsed order.
  const std::vector<std::string> army = {"sbps\\pvp\\race_ork\\heroes\\ork_warboss", kMek};
  const std::vector<std::string> records = {kFarseer, kSorcerer, kMek};
  const HeroMap to_mek = {{army[0], kMek}};
  check(match_picker_record(army, 0, kHeroes, records, true, to_mek) == 2, "test_r43_the_files_heros_record");
  check(match_picker_record(army, 1, kHeroes, records, true) == 2, "test_r43_a_last_stand_entry_has_its_own_record");
  const HeroMap to_farseer = {{army[0], kFarseer}};
  const std::vector<std::string> mapped_army = {army[0], kMek, kFarseer};
  check(match_picker_record(mapped_army, 0, kHeroes, records, true, to_farseer) == 0,
        "test_r43_a_mapped_hero_of_another_army");
  check(match_picker_record(army, 0, kHeroes, records, false, to_mek) == -1,
        "test_r46_another_slot_keeps_the_games_model");
  check(match_picker_record(army, 0, kHeroes, records, true) == -1, "test_r46_no_line_keeps_the_games_model");
  check(match_picker_record(army, 0, kHeroes, {kFarseer}, true, to_mek) == -1 &&
            match_picker_record(army, 9, kHeroes, records, true, to_mek) == -1,
        "test_r46_without_a_record_or_entry_keeps_the_games_model");

  printf("%d failed\n", failures);
  return failures;
}
