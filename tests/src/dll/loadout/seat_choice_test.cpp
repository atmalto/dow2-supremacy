// spec loadout/travel R3, R4, R8, R16-R18 and loadout/seat-dll R5. Exit code = number of failed tests.
#include <cstdio>
#include <string>
#include <vector>

#include "mock_player.h"
#include "seat_choice.h"

namespace {
const std::string kMarine = "sbps\\core\\race_marine\\survive\\tactical_marine_hero";
const std::string kOrk = "sbps\\core\\race_ork\\survive\\mekboy_hero";
const std::string kTyrant = "sbps\\core\\race_tyranid\\survive\\hive_tyrant_hero";
const std::string kTauCommander = "sbps\\core\\race_tau\\survive\\commander_hero";
const std::string kEthereal = "sbps\\core\\race_tau\\survive\\tau_ethereal";
const std::string kSkCaptain = "sbps\\pvp\\race_marine\\heroes\\sm_force_commander";
const std::string kSkEthereal = "sbps\\pvp\\race_tau\\heroes\\tau_ethereal";
const HeroMap kMap = {{kSkCaptain, kTyrant}, {kSkCaptain, kMarine}, {kSkEthereal, kEthereal}};
const std::vector<MatchPlayerRecord> kPlayers = {{1000, true, "orks", 11, kOrk},
                                                 {1001, false, "space_marines", 0, kSkCaptain},
                                                 {1002, true, "tyranids", 22, kTyrant},
                                                 {1003, true, "space_marines", 33, kMarine},
                                                 {1004, false, "orks", 0, kOrk},
                                                 {1005, false, "space_marines", 0, kMarine}};
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

void receive(ReceivedLoadouts& store, std::uint64_t player, const std::string& hero) {
  HeroLoadoutRecord record;
  record.player = player;
  record.hero = hero;
  store.keep(record);
}

bool is_refused(const SeatChoice& choice) { return choice.refusal && choice.seat < 0; }

SeatChoice ask(const std::vector<MatchPlayerRecord>& players, const ReceivedLoadouts& store, int id,
               AiSeatTest ai_test = AiSeatTest::Off) {
  return choose_seat(false, players, store, id, ai_test, kMap);
}

bool is_filled_with(const SeatChoice& choice, std::uint64_t player, const std::string& hero) {
  return !choice.refusal && choice.loadout.player == player && choice.loadout.hero == hero;
}
}  // namespace

int main() {
  ReceivedLoadouts store;
  receive(store, 11, kOrk);
  receive(store, 33, kMarine);
  receive(store, 11, kMarine);

  const SeatChoice first = ask(kPlayers, store, 1000);
  check(is_filled_with(first, 11, kOrk) && first.seat == 0, "test_r4_human_gets_its_own_received_hero");
  const SeatChoice other = ask(kPlayers, store, 1003);
  check(is_filled_with(other, 33, kMarine) && other.seat == 3, "test_r4_another_human_gets_what_that_player_sent");
  check(is_refused(ask(kPlayers, store, 1002)), "test_r4_nothing_received_is_refused");
  check(is_refused(ask(kPlayers, ReceivedLoadouts(), 1000)), "test_r4_empty_store_is_refused");

  check(is_refused(choose_seat(true, kPlayers, store, 1000, AiSeatTest::Off, kMap)),
        "test_r5_last_stand_match_is_left_alone");
  check(is_refused(ask(kPlayers, store, 1004)), "test_r5_ai_player_is_not_filled");
  check(is_refused(ask(kPlayers, store, 999)), "test_r5_unknown_player_is_refused");

  // The local player is the first human (11): the first AI seat whose hero it sent is seat 1 (through the map).
  const SeatChoice ally = ask(kPlayers, store, 1001, AiSeatTest::Loopback);
  check(is_filled_with(ally, 11, kMarine) && ally.seat == 1,
        "test_r8_loopback_fills_the_first_ai_seat_from_the_own_received_hero");
  check(is_refused(ask(kPlayers, store, 1004, AiSeatTest::Loopback)) &&
            is_refused(ask(kPlayers, store, 1005, AiSeatTest::Loopback)),
        "test_r8_loopback_fills_only_one_ai_seat");
  check(is_refused(ask(kPlayers, ReceivedLoadouts(), 1001, AiSeatTest::Loopback)),
        "test_r8_loopback_without_received_bytes_fills_nothing");

  receive(store, kMockPlayerId, kOrk);
  check(is_refused(ask(kPlayers, store, 1001, AiSeatTest::MockPlayer)),
        "test_r11_a_hero_the_mock_did_not_send_is_not_filled");
  const SeatChoice mock = ask(kPlayers, store, 1004, AiSeatTest::MockPlayer);
  check(is_filled_with(mock, kMockPlayerId, kOrk) && mock.seat == 4, "test_r11_the_ai_seat_is_filled_from_the_mock");

  // loadout/desync-checks R2: received in an earlier lobby, nothing since, still used. A fix turns this around.
  ReceivedLoadouts earlier;
  receive(earlier, 33, kMarine);
  receive(earlier, 11, kOrk);  // all the later lobby brings: player 33 sends nothing
  check(is_filled_with(ask(kPlayers, earlier, 1003), 33, kMarine),
        "test_desync_r2_known_risk_an_earlier_loadout_still_fills_a_later_match");

  // Two players in the lobby: nothing this computer (player 11) sends comes back to it.
  ReceivedLoadouts two_players;
  receive(two_players, 33, kMarine);  // from the other computer
  HeroLoadoutRecord sent;
  sent.player = 11;
  sent.hero = kOrk;
  two_players.keep_sent(sent, 11);
  const SeatChoice own = ask(kPlayers, two_players, 1000);
  check(is_filled_with(own, 11, kOrk) && own.seat == 0, "test_r16_own_seat_is_filled_without_the_message_coming_back");
  sent.wargear[3].name = "changed";
  two_players.keep_sent(sent, 11);
  check(ask(kPlayers, two_players, 1000).loadout.wargear[3].name == "changed",
        "test_r16_the_newest_sent_wargear_is_the_one_kept");
  sent.player = kMockPlayerId;
  check(!two_players.keep_sent(sent, 11) && two_players.size() == 2,
        "test_r16_a_hero_sent_under_another_identity_is_not_kept");

  // One match as the two computers read it: entry types 0/3/1 on the host, 3/0/4 on the joiner.
  const std::vector<MatchPlayerRecord> on_host = {{1000, is_human_player_type(0), "space_marines", 22, kMarine},
                                                  {1001, is_human_player_type(3), "orks", 11, kOrk},
                                                  {1003, is_human_player_type(1), "orks", 0, kOrk}};
  const std::vector<MatchPlayerRecord> on_joiner = {{1000, is_human_player_type(3), "space_marines", 22, kMarine},
                                                    {1001, is_human_player_type(0), "orks", 11, kOrk},
                                                    {1003, is_human_player_type(4), "orks", 0, kOrk}};
  ReceivedLoadouts both;
  receive(both, 22, kMarine);
  receive(both, 11, kOrk);
  bool same = true;
  for (int id : {1000, 1001}) {
    const SeatChoice host = ask(on_host, both, id);
    const SeatChoice joiner = ask(on_joiner, both, id);
    same = same && !host.refusal && !joiner.refusal && host.seat == joiner.seat &&
           host.loadout.player == joiner.loadout.player && host.loadout.hero == joiner.loadout.hero;
  }
  check(same, "test_r17_both_computers_fill_both_players_alike");
  check(is_refused(ask(on_host, both, 1003)) && is_refused(ask(on_joiner, both, 1003)),
        "test_r17_an_ai_stays_unfilled_on_both");
  check(!is_human_player_type(7) && !is_human_player_type(8), "test_r17_an_empty_entry_is_not_human");

  std::vector<MatchPlayerRecord> crowd(9, {1, false, "orks", 0, kOrk});
  crowd[7] = {7000, true, "orks", 11, kOrk};
  crowd[8] = {8000, true, "orks", 11, kOrk};
  check(ask(crowd, store, 7000).seat == 7, "test_r5_eighth_seat_is_the_last_filled");
  check(is_refused(ask(crowd, store, 8000)), "test_r5_seat_past_the_eighth_is_refused");

  // Two heroes of one race: the slot's hero decides.
  ReceivedLoadouts tau;
  receive(tau, 11, kTauCommander);
  receive(tau, 11, kEthereal);
  check(tau.size() == 2, "test_r3_two_heroes_of_one_race_are_both_kept");
  const std::vector<MatchPlayerRecord> picks = {{9000, true, "t_tau", 11, kEthereal},
                                                {9001, true, "t_tau", 11, kTauCommander},
                                                {9002, true, "t_tau", 11, "SBPS\\core\\race_tau\\survive\\tau_ethereal.rbf"},
                                                {9003, true, "t_tau", 11, kSkEthereal},
                                                {9004, true, "t_tau", 11, "sbps\\pvp\\race_tau\\heroes\\unlisted"},
                                                {9005, true, "t_tau", 11, ""}};
  check(is_filled_with(ask(picks, tau, 9000), 11, kEthereal) && is_filled_with(ask(picks, tau, 9001), 11, kTauCommander),
        "test_r18_the_slots_hero_picks_the_loadout");
  check(is_filled_with(ask(picks, tau, 9002), 11, kEthereal), "test_r18_case_and_extension_do_not_matter");
  check(is_filled_with(ask(picks, tau, 9003), 11, kEthereal), "test_r18_a_skirmish_hero_gets_the_files_hero");
  check(is_refused(ask(picks, tau, 9004)), "test_r18_without_a_line_no_hero_of_the_race_is_guessed");
  check(is_refused(ask(picks, tau, 9005)), "test_r18_a_hero_the_lists_do_not_hold_is_not_filled");
  check(is_refused(choose_seat(false, picks, tau, 9003, AiSeatTest::Off)), "test_r18_without_a_file_no_guess");
  // The marine line to the tyrant comes first, but only the marine hero was received.
  const std::vector<MatchPlayerRecord> captain = {{9006, true, "space_marines", 33, kSkCaptain}};
  check(is_filled_with(ask(captain, store, 9006), 33, kMarine), "test_r18_the_first_line_whose_hero_was_received");
  ReceivedLoadouts modded;
  receive(modded, 11, "sbps\\squats\\squat_hero");
  check(!ask({{9100, true, "squats", 11, "sbps\\squats\\squat_hero"}}, modded, 9100).refusal,
        "test_r18_a_mod_hero_needs_no_race_folder");

  ReceivedLoadouts full;
  for (int at = 0; at < 300; ++at) receive(full, 1, "sbps\\hero_" + std::to_string(at));
  check(full.size() == 256, "test_r3_at_most_256_are_kept");
  receive(full, 1, "");
  check(full.size() == 256, "test_r3_a_record_without_a_hero_is_not_kept");

  // Switched off (nothing calls it), kept working.
  const std::vector<RaceFolderRecord> races = {{"racebps\\orks", "race_ork"}, {"racebps\\squats.rbf", "race_squat"}};
  check(folder_of_race(races, "ORKS") == "race_ork" && folder_of_race(races, "squats") == "race_squat" &&
            folder_of_race(races, "eldar").empty() && folder_of_race(races, "").empty(),
        "test_r18_switched_off_folder_of_race_still_answers");
  printf("%d failed\n", failures);
  return failures;
}
