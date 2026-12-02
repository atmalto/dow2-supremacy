// spec ui/tls-flow R1, R2, R4, R5, R7-R10, ui/menu-skin R3, R4 and tls/hero-flow R2 (test_flow_*).
// Exit code = number of failed tests.
#include <cstdio>
#include <string>

#include "tls_flow.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

std::string loaded(const std::string& panel, const std::string& movie) {
  return "name:=_level0.display_item." + panel + ".panel_mc;url:=DATA:ui/movies/front_end/" + movie + ".gfx;";
}

// Frames pass until the flow raises a callback; an empty path if it never does.
MenuCall next_call(TlsFlow& flow) {
  for (int frame = 0; frame < 1000; ++frame) {
    const MenuCall call = flow.tick();
    if (!call.path.empty()) return call;
  }
  return {};
}

std::string next_command(TlsFlow& flow) { return next_call(flow).path; }

const std::string kPicker = "_level0.display_item.panel2_mc.panel_mc.hero_selection_mc.";

// What the game reports when the lobby opens with "Select Hero" over it.
void open_lobby_with_picker(TlsFlow& flow) {
  flow.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  flow.observe(kPicker + "OnSelectHero", "0");
}

const std::string kTls = "_level0.display_item.panel3_mc.panel_mc";

// Hero selection's "Ready" is what brings up the gear screen.
void open_gear_screen(TlsFlow& flow) {
  flow.observe("OnLoadInit", loaded("panel3_mc", "last_stand_matchmaking"));
  flow.observe(kTls + ".hero_selection_mc.OnClickAccept", "");
}

void press_gear_ready(TlsFlow& flow) {
  flow.observe("OnPress", "/accept_btn");
  flow.observe("OnRelease", "/accept_btn");
}
}  // namespace

int main() {
  TlsFlow ready;
  check(!ready.is_gear_screen_shown(), "test_r5_no_gear_screen_at_start");
  open_gear_screen(ready);
  check(ready.is_gear_screen_shown(), "test_r5_hero_ready_shows_the_gear_screen");
  ready.request_skirmish();
  const std::string leave = next_command(ready);
  ready.observe("OnUnload", loaded("panel3_mc", "last_stand_matchmaking"));
  ready.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  const std::string open = next_command(ready);
  check(leave == kTls + ".OnClickBack" && open == "_level0.display_item.panel1_mc.panel_mc.OnClickPrivateMatch" &&
            next_command(ready).empty(),
        "test_r1_the_button_leaves_tls_then_opens_the_skirmish_lobby_once");

  // Back from the gear screen can stop at hero selection: the movie stays and Back is raised once more.
  TlsFlow twice;
  open_gear_screen(twice);
  twice.request_skirmish();
  const std::string first = next_command(twice);
  const std::string second = next_command(twice);
  check(first == kTls + ".OnClickBack" && second == first && next_command(twice).empty(),
        "test_r1_back_is_raised_at_most_twice");
  open_lobby_with_picker(ready);
  check(next_command(ready) == kPicker + "OnClickAccept" && next_command(ready).empty(),
        "test_r1_select_hero_is_accepted_once");
  check(ready.is_setup_screen_shown(), "test_r1_the_map_and_slots_screen_is_then_shown");
  ready.observe("_level0.display_item.panel2_mc.panel_mc.OnClickSelectHero", "");
  ready.observe(kPicker + "OnSelectHero", "0");
  check(next_command(ready).empty(), "test_r1_a_reopened_select_hero_stays");

  TlsFlow own;
  open_lobby_with_picker(own);
  check(next_command(own).empty(), "test_r1_a_lobby_the_player_opened_keeps_select_hero");
  check(!own.is_setup_screen_shown(), "test_r5_no_button_while_select_hero_is_open");
  own.request_configure();
  check(next_command(own).empty(), "test_r5_no_click_while_select_hero_is_open");
  own.observe(kPicker + "OnClickAccept", "");
  check(own.is_setup_screen_shown(), "test_r5_ready_on_select_hero_shows_the_button");
  own.observe(kPicker + "OnSelectHero", "0");
  own.observe(kPicker + "OnClickCancel", "");
  check(own.is_setup_screen_shown(), "test_r5_back_on_select_hero_shows_the_button");

  TlsFlow tls_picker;
  tls_picker.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  tls_picker.observe("_level0.display_item.panel3_mc.panel_mc.hero_selection_mc.OnSelectHero", "0");
  check(tls_picker.is_setup_screen_shown(), "test_r5_another_screens_hero_list_is_ignored");

  TlsFlow stock;
  open_gear_screen(stock);
  press_gear_ready(stock);
  check(next_command(stock).empty(), "test_r2_the_games_own_ready_is_not_redirected");
  check(!stock.is_gear_screen_shown(), "test_r5_ready_leaves_the_gear_screen");

  TlsFlow back;
  open_gear_screen(back);
  back.observe(kTls + ".OnClickBack", "");
  check(!back.is_gear_screen_shown() && next_command(back).empty(), "test_r2_leaving_by_back_redirects_nothing");

  TlsFlow elsewhere;
  elsewhere.observe("_level0.display_item.panel2_mc.panel_mc.hero_selection_mc.OnClickAccept", "");
  elsewhere.request_skirmish();
  check(!elsewhere.is_gear_screen_shown() && next_command(elsewhere).empty(),
        "test_r5_a_click_without_a_gear_screen_does_nothing");
  TlsFlow lobby;
  check(!lobby.is_setup_screen_shown(), "test_r5_no_lobby_at_start");
  lobby.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  check(lobby.is_setup_screen_shown(), "test_r5_the_skirmish_lobby_is_open");
  lobby.request_configure();
  const std::string out = next_command(lobby);
  lobby.observe("OnUnload", loaded("panel2_mc", "game_setup_movie"));
  lobby.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  const std::string hero = next_command(lobby);
  check(out == "_level0.display_item.panel2_mc.panel_mc.OnClickBack" &&
            hero == "_level0.display_item.panel1_mc.panel_mc.OnClickLastStand",
        "test_r4_the_button_leads_from_the_lobby_to_hero_selection");
  check(!lobby.is_setup_screen_shown(), "test_r5_the_lobby_is_closed_after_leaving_it");

  TlsFlow match;
  match.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  match.observe("OnLoadMovieComplete", "/background");
  check(match.is_setup_screen_shown(), "test_r5_other_pictures_leave_the_lobby_open");
  match.observe("OnLoadMovieComplete", "/mp_mc/minimap");
  check(!match.is_setup_screen_shown(), "test_r5_a_loading_screen_closes_the_lobby");

  TlsFlow returned;
  returned.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  returned.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  check(!returned.is_setup_screen_shown(), "test_r5_the_main_menu_closes_the_lobby");

  TlsFlow picked;
  open_gear_screen(picked);
  picked.request_skirmish({3, 4});
  next_command(picked);
  picked.observe("OnUnload", loaded("panel3_mc", "last_stand_matchmaking"));
  picked.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  next_command(picked);
  open_lobby_with_picker(picked);
  const MenuCall army = next_call(picked);
  const MenuCall hero_call = next_call(picked);
  const MenuCall accept = next_call(picked);
  check(army.path == kPicker + "OnSelectDropDownItem" && army.argument == "0;3",
        "test_flow_r2_the_button_selects_the_heros_army");
  check(hero_call.path == kPicker + "OnSelectHero" && hero_call.argument == "4",
        "test_flow_r2_then_the_heros_entry");
  check(accept.path == kPicker + "OnClickAccept" && next_command(picked).empty(), "test_flow_r2_then_accepts_once");

  TlsFlow left;
  open_gear_screen(left);
  left.request_skirmish({3, 4});
  next_command(left);
  left.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  next_command(left);
  open_lobby_with_picker(left);
  next_call(left);
  left.observe(kPicker + "OnClickCancel", "");
  check(next_command(left).empty(), "test_flow_r2_a_picker_the_player_closes_is_left_alone");

  // A later visit: the game loads "Select Hero" and raises no OnSelectHero.
  const std::string picker_movie = "name:=_level0.display_item.panel2_mc.panel_mc.hero_selection_mc;"
                                   "url:=DATA:ui/movies/front_end/hero_selection_panel.gfx;";
  TlsFlow silent;
  open_gear_screen(silent);
  silent.request_skirmish({4, 3});
  next_command(silent);
  silent.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  next_command(silent);
  silent.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  silent.observe("OnLoadInit", picker_movie);
  check(!silent.is_setup_screen_shown(), "test_flow_r2_a_loaded_select_hero_covers_the_lobby");
  const MenuCall first_call = next_call(silent);
  check(first_call.path == kPicker + "OnSelectDropDownItem" && first_call.argument == "0;4" &&
            next_call(silent).argument == "3" && next_command(silent) == kPicker + "OnClickAccept",
        "test_flow_r2_select_hero_is_picked_without_being_announced");
  silent.observe("OnUnload", picker_movie);
  check(silent.is_setup_screen_shown(), "test_flow_r2_an_unloaded_select_hero_leaves_the_lobby");

  // R7: the player's own hero slot, in a lobby "Play Supremacy" opened.
  const std::string kSlotClick = "_level0.display_item.panel2_mc.panel_mc.player_list_panel_mc.OnHeroClick";
  TlsFlow slot;
  open_gear_screen(slot);
  slot.request_skirmish();
  next_command(slot);
  slot.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  next_command(slot);
  open_lobby_with_picker(slot);
  next_command(slot);  // accepts "Select Hero"
  check(!slot.observe(kSlotClick, "1"), "test_r7_another_slot_keeps_the_games_behaviour");
  // The game hands one command to several handlers: each of them has to be kept from it.
  const bool kept = slot.observe(kSlotClick, "0") && slot.observe(kSlotClick, "0");
  check(kept, "test_r7_the_own_slot_click_is_kept_from_the_game");
  const std::string back_out = next_command(slot);
  slot.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  check(back_out == "_level0.display_item.panel2_mc.panel_mc.OnClickBack" &&
            next_command(slot) == "_level0.display_item.panel1_mc.panel_mc.OnClickLastStand",
        "test_r7_the_own_slot_click_leads_to_hero_selection");
  slot.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  check(!slot.observe(kSlotClick, "0") && next_command(slot).empty(),
        "test_r7_a_later_lobby_the_player_opened_keeps_the_games_behaviour");

  TlsFlow own_lobby;
  own_lobby.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  check(!own_lobby.observe(kSlotClick, "0") && next_command(own_lobby).empty(),
        "test_r7_a_lobby_not_opened_by_the_button_keeps_the_games_behaviour");

  // R8: the cover over the screens passed on the way.
  TlsFlow cover;
  open_gear_screen(cover);
  check(!cover.is_covered(), "test_r8_no_cover_before_a_button_is_clicked");
  cover.request_skirmish({4, 3});
  check(cover.is_covered(), "test_r8_play_skirmish_puts_the_cover_up");
  next_command(cover);
  cover.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  next_command(cover);
  open_lobby_with_picker(cover);
  next_call(cover);
  next_call(cover);
  next_call(cover);  // accept
  check(cover.is_covered(), "test_r8_the_cover_stays_while_the_last_callback_takes_effect");
  for (int frame = 0; frame < 200; ++frame) cover.tick();
  check(!cover.is_covered(), "test_r8_the_cover_comes_off_in_the_lobby");

  cover.request_configure();
  next_command(cover);
  cover.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  check(cover.is_covered(), "test_r8_the_way_back_is_covered");
  next_command(cover);
  for (int frame = 0; frame < 200; ++frame) cover.tick();
  check(!cover.is_covered(), "test_r8_the_cover_comes_off_at_hero_selection");

  TlsFlow stalled;
  open_gear_screen(stalled);
  stalled.request_skirmish();
  for (int frame = 0; frame < 2000; ++frame) stalled.tick();  // the lobby never appears
  check(!stalled.is_covered(), "test_r8_a_stalled_step_never_keeps_the_cover");

  TlsFlow stock_ready;
  open_gear_screen(stock_ready);
  press_gear_ready(stock_ready);
  check(!stock_ready.is_covered(), "test_r8_the_games_own_buttons_are_never_covered");

  // menu-skin R3, R4: the loading screen names the destination and its bar follows the steps.
  TlsFlow trip;
  open_gear_screen(trip);
  trip.request_skirmish({4, 3});
  check(trip.destination() == Destination::SkirmishLobby, "test_r3_play_skirmish_heads_for_the_lobby");
  float last = trip.progress();
  bool never_back = true, advanced = false;
  const auto watch = [&](int frames) {
    for (int frame = 0; frame < frames; ++frame) {
      trip.tick();
      if (!trip.is_covered()) break;
      never_back = never_back && trip.progress() >= last;
      advanced = advanced || trip.progress() > last;
      last = trip.progress();
    }
  };
  watch(200);
  trip.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  watch(100);
  open_lobby_with_picker(trip);
  watch(1000);
  check(never_back && advanced, "test_r4_the_bar_advances_and_never_goes_back");
  check(!trip.is_covered() && last >= 0.999f, "test_r4_the_bar_is_full_when_the_screen_comes_off");

  trip.request_configure();
  check(trip.destination() == Destination::HeroConfiguration && trip.progress() < 0.05f,
        "test_r3_configure_heads_for_the_hero_and_starts_empty");

  check(std::string(loading_title(Destination::SkirmishLobby)) == "Entering Supremacy Lobby..." &&
            std::string(loading_title(Destination::HeroConfiguration)) == "Loading Supremacy hero...",
        "test_r3_each_destination_has_its_title");

  // R9: the game's own "Select Hero" button in Supremacy mode.
  const std::string kSelectHero = "_level0.display_item.panel2_mc.panel_mc.OnClickSelectHero";
  TlsFlow supremacy;
  open_gear_screen(supremacy);
  supremacy.request_skirmish();
  next_command(supremacy);
  supremacy.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  next_command(supremacy);
  open_lobby_with_picker(supremacy);
  next_command(supremacy);  // accepts "Select Hero"
  check(!supremacy.is_notice_shown(), "test_r9_no_notice_before_the_click");
  const bool blocked = supremacy.observe(kSelectHero, "") && supremacy.observe(kSelectHero, "");
  check(blocked && supremacy.is_notice_shown() && next_command(supremacy).empty(),
        "test_r9_select_hero_is_blocked_and_the_notice_shown");
  supremacy.close_notice();
  check(!supremacy.is_notice_shown() && supremacy.is_setup_screen_shown(),
        "test_r9_closing_the_notice_leaves_the_lobby_as_it_was");
  supremacy.observe(kSelectHero, "");
  supremacy.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  check(!supremacy.is_notice_shown(), "test_r9_leaving_the_lobby_takes_the_notice_away");
  supremacy.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  check(!supremacy.observe(kSelectHero, "") && !supremacy.is_notice_shown(),
        "test_r9_a_later_stock_lobby_keeps_the_button");

  TlsFlow plain;
  plain.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  check(!plain.observe(kSelectHero, "") && !plain.is_notice_shown(), "test_r9_a_stock_lobby_keeps_the_button");

  // R4 from a public lobby: its Back leads to the public game list.
  const std::string kList = "_level0.display_item.panel2_mc.panel_mc";
  const std::string kPublicLobby = loaded("panel1_mc", "game_setup_movie");
  TlsFlow open_to_all;
  open_to_all.observe("OnLoadInit", kPublicLobby);
  open_to_all.request_configure();
  next_command(open_to_all);  // Back in the lobby
  open_to_all.observe("OnUnload", kPublicLobby);
  open_to_all.observe("OnLoadInit", loaded("panel2_mc", "game_list_movie"));
  const std::string leave_list = next_command(open_to_all);
  open_to_all.observe("OnUnload", loaded("panel2_mc", "game_list_movie"));
  open_to_all.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  check(leave_list == kList + ".OnClickBack" &&
            next_command(open_to_all) == "_level0.display_item.panel1_mc.panel_mc.OnClickLastStand",
        "test_r4_a_public_lobby_is_left_through_the_game_list");

  TlsFlow browsing;
  browsing.observe("OnLoadInit", loaded("panel2_mc", "game_list_movie"));
  check(next_command(browsing).empty() && !browsing.is_covered(), "test_r4_the_players_own_game_list_is_left_alone");

  // R8: a trip whose next screen never comes is given up.
  TlsFlow lost;
  lost.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  lost.request_configure();
  next_command(lost);
  for (int frame = 0; frame < 2000; ++frame) lost.tick();
  lost.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  check(next_command(lost).empty(), "test_r8_a_stalled_trip_raises_nothing_later");
  lost.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
  lost.request_configure();
  check(lost.is_covered() && !next_command(lost).empty(), "test_r8_the_buttons_work_after_a_stalled_trip");

  TlsFlow idle;
  idle.request_configure();
  check(next_command(idle).empty(), "test_r5_a_click_without_a_lobby_does_nothing");

  // R10: Last Stand entered from the lobby has no way on to Last Stand.
  const std::string kLastStand = "_level0.display_item.panel1_mc.panel_mc.OnClickLastStand";
  const auto go_to_configure = [](TlsFlow& flow) {
    flow.observe("OnLoadInit", loaded("panel2_mc", "game_setup_movie"));
    flow.request_configure();
    next_command(flow);  // Back in the lobby
    flow.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
    next_command(flow);  // Last Stand
  };

  TlsFlow configured;
  go_to_configure(configured);
  configured.observe("OnLoadInit", loaded("panel3_mc", "last_stand_matchmaking"));
  check(!configured.is_gear_ready_blocked(), "test_r10_hero_selections_ready_is_not_blocked");
  configured.observe(kTls + ".hero_selection_mc.OnClickAccept", "");
  check(configured.is_gear_ready_blocked() && !configured.is_notice_shown(), "test_r10_the_gear_ready_is_blocked");
  configured.click_blocked_ready();
  check(configured.notice() == Notice::LastStandReady && configured.is_gear_screen_shown() &&
            next_command(configured).empty(),
        "test_r10_clicking_it_shows_the_notice_and_stays");
  configured.close_notice();
  check(!configured.is_notice_shown() && configured.is_gear_ready_blocked(),
        "test_r10_closing_the_notice_leaves_the_gear_screen");
  configured.observe(kTls + ".OnClickBack", "");
  check(!configured.is_gear_ready_blocked(), "test_r10_nothing_is_blocked_once_back_leaves_the_gear_screen");
  configured.observe(kTls + ".hero_selection_mc.OnClickAccept", "");
  configured.request_skirmish();
  check(next_command(configured) == kTls + ".OnClickBack", "test_r10_play_supremacy_still_leads_to_the_lobby");

  TlsFlow revisit;
  go_to_configure(revisit);
  open_gear_screen(revisit);
  revisit.click_blocked_ready();
  revisit.observe("OnLoadInit", loaded("panel1_mc", "main_menu"));
  check(!revisit.is_notice_shown(), "test_r10_leaving_last_stand_takes_the_notice_away");
  open_gear_screen(revisit);
  check(!revisit.is_gear_ready_blocked(), "test_r10_a_later_visit_from_the_main_menu_keeps_ready");

  TlsFlow unopened;  // the trip's Last Stand never came; the player opens it themselves
  go_to_configure(unopened);
  unopened.observe(kLastStand, "");
  open_gear_screen(unopened);
  check(!unopened.is_gear_ready_blocked(), "test_r10_the_players_own_visit_keeps_ready");

  TlsFlow standard;
  open_gear_screen(standard);
  standard.click_blocked_ready();
  check(!standard.is_gear_ready_blocked() && !standard.is_notice_shown(), "test_r10_a_standard_visit_keeps_ready");

  check(std::string(notice_text(Notice::LastStandReady)) ==
                "To proceed to The Last Stand, enter through the standard Last Stand mode." &&
            std::string(notice_text(Notice::SelectHero)) ==
                "To configure a skirmish hero, enter from the default skirmish menu.",
        "test_r10_each_blocked_button_has_its_own_notice");

  // spec ui/lobby-gear R7, R23
  TlsFlow offering;
  open_lobby_with_picker(offering);
  offering.observe(kPicker + "OnClickCancel", "");
  check(offering.is_in_lobby() && offering.shows_lobby_button(), "test_lobby_gear_r22_without_the_option_old_offers_its_button");

  TlsFlow unoffered;
  unoffered.switch_off();
  open_lobby_with_picker(unoffered);
  unoffered.observe(kPicker + "OnClickCancel", "");
  check(unoffered.is_in_lobby() && !unoffered.shows_lobby_button(), "test_lobby_gear_r7_no_configure_button");
  unoffered.request_configure();
  check(!unoffered.is_covered(), "test_lobby_gear_r23_a_trip_never_starts");

  TlsFlow unoffered_gear;
  unoffered_gear.switch_off();
  open_gear_screen(unoffered_gear);
  unoffered_gear.request_skirmish();
  check(!unoffered_gear.shows_gear_screen_button() && !unoffered_gear.is_covered(), "test_lobby_gear_r23_no_play_button");

  printf("%d failed\n", failures);
  return failures;
}
