#include "tls_flow.h"

namespace {
// The text between `key` and the next ';' of a movie notification, or "".
std::string field(const std::string& argument, const std::string& key) {
  const size_t at = argument.find(key);
  if (at == std::string::npos) return "";
  const size_t start = at + key.size();
  const size_t end = argument.find(';', start);
  return end == std::string::npos ? "" : argument.substr(start, end - start);
}

bool is_movie(const std::string& url, const char* stem) {
  return url.find(std::string("/") + stem + ".gfx") != std::string::npos;
}
}  // namespace

const char* loading_title(Destination destination) {
  return destination == Destination::SkirmishLobby ? "Entering Supremacy Lobby..." : "Loading Supremacy hero...";
}

const char* notice_text(Notice notice) {
  switch (notice) {
    case Notice::SelectHero:
      return "To configure a skirmish hero, enter from the default skirmish menu.";
    case Notice::LastStandReady:
      return "To proceed to The Last Stand, enter through the standard Last Stand mode.";
    default:
      return "";
  }
}

void TlsFlow::move_to(Step step) {
  step_ = step;
  frames_ = kSettleFrames;
}

void TlsFlow::start_trip(Destination destination) {
  destination_ = destination;
  done_ = 0.0f;
  arriving_ = false;
  cover_frames_ = kMostCoveredFrames;
}

void TlsFlow::reach(float done) {
  if (done > done_) done_ = done;
}

void TlsFlow::arrive() {
  arriving_ = true;
  cover_frames_ = kArrivalFrames;
}

float TlsFlow::progress() const {
  if (!arriving_) return done_;
  const float run = static_cast<float>(kArrivalFrames - cover_frames_) / (kArrivalFrames - kFullBarFrames);
  return done_ + (1.0f - done_) * (run < 1.0f ? run : 1.0f);
}

void TlsFlow::close_lobby() {
  lobby_.clear();
  picker_open_ = false;
  lobby_from_button_ = false;
  close_notice();
  if (step_ == Step::AwaitPicker || is_picking()) {
    step_ = Step::Idle;
    cover_frames_ = 0;
  }
}

bool TlsFlow::is_picking() const {
  return step_ == Step::SelectArmy || step_ == Step::SelectHero || step_ == Step::AcceptPicker;
}

// The player hosts a lobby "Play Supremacy" opened, so the first slot is theirs.
bool TlsFlow::is_own_slot_click(const std::string& name, const std::string& argument) const {
  return lobby_from_button_ && !lobby_.empty() && argument == "0" &&
         name == lobby_ + ".player_list_panel_mc.OnHeroClick";
}

// Only the player raises it: the flow's own pick is over by the time they can.
bool TlsFlow::is_blocked_select_hero(const std::string& name) const {
  return lobby_from_button_ && !lobby_.empty() && step_ == Step::Idle && name == lobby_ + ".OnClickSelectHero";
}

bool TlsFlow::observe(const std::string& name, const std::string& argument) {
  if (is_own_slot_click(name, argument)) {
    request_configure();
    return true;
  }
  if (is_blocked_select_hero(name)) {
    notice_ = Notice::SelectHero;
    return true;
  }
  // The player's own way into Last Stand: callbacks the flow raises are not observed.
  if (!menu_.empty() && name == menu_ + ".OnClickLastStand") tls_from_lobby_ = false;
  if (name == "OnRelease" && argument == "/accept_btn") {
    gear_open_ = false;  // the gear screen's own "Ready" goes on to Last Stand
  } else if (name == "OnLoadMovieComplete" && argument.rfind("/mp_mc/", 0) == 0) {
    // Only a loading screen has these pictures, and the lobby it replaces reports no unload.
    close_lobby();
  } else if (name == "OnLoadInit" || name == "OnUnload") {
    observe_movie(name, argument);
  } else {
    observe_command(name);
    observe_picker(name);
  }
  return false;
}

// Hero selection's "Ready" brings up the gear screen, which is part of the same movie; Back leaves it.
void TlsFlow::observe_command(const std::string& name) {
  if (tls_.empty()) return;
  if (name == tls_ + ".hero_selection_mc.OnClickAccept") {
    gear_open_ = true;
  } else if (name == tls_ + ".OnClickBack") {
    gear_open_ = false;
  }
}

void TlsFlow::observe_movie(const std::string& name, const std::string& argument) {
  const bool loaded = name == "OnLoadInit";
  const std::string url = field(argument, "url:=");
  const std::string panel = loaded ? field(argument, "name:=") : "";
  if (is_movie(url, "last_stand_matchmaking")) {
    tls_ = panel;
    gear_open_ = false;
    // Left by the player before the redirect was raised.
    if (!loaded && step_ == Step::LeaveTls) step_ = Step::Idle;
  } else if (is_movie(url, "game_setup_movie")) {
    if (loaded) {
      lobby_ = panel;
      picker_open_ = false;
    } else {
      close_lobby();
    }
  } else if (is_movie(url, "hero_selection_panel")) {
    // The game announces "Select Hero" (OnSelectHero) only on some visits; its movie loads on all of them.
    if (lobby_.empty() || field(argument, "name:=") != lobby_ + ".hero_selection_mc") return;
    if (loaded) {
      open_picker();
    } else {
      picker_open_ = false;
      if (is_picking()) step_ = Step::Idle;
    }
  } else if (is_movie(url, "game_list_movie")) {
    if (loaded && step_ == Step::AwaitMenuForHero) {
      list_ = panel;
      move_to(Step::LeaveGameList);
    } else if (!loaded && step_ == Step::LeaveGameList) {
      step_ = Step::AwaitMenuForHero;  // left before its Back was raised
    }
  } else if (is_movie(url, "main_menu")) {
    menu_ = panel;
    if (!loaded) return;
    gear_open_ = false;
    tls_from_lobby_ = false;
    close_lobby();
    if (step_ == Step::AwaitMenuForLobby) move_to(Step::OpenLobby);
    if (step_ == Step::AwaitMenuForHero) move_to(Step::OpenHero);
  }
}

void TlsFlow::open_picker() {
  picker_open_ = true;
  if (step_ == Step::AwaitPicker) move_to(pick_.is_chosen() ? Step::SelectArmy : Step::AcceptPicker);
}

// The lobby's "Select Hero" overlay: the TLS screens have a list of the same name, so the path matters.
void TlsFlow::observe_picker(const std::string& name) {
  if (lobby_.empty()) return;
  const std::string picker = lobby_ + ".hero_selection_mc.";
  if (name == picker + "OnSelectHero") {
    open_picker();
  } else if (name == picker + "OnClickAccept" || name == picker + "OnClickCancel") {
    picker_open_ = false;
    if (is_picking()) step_ = Step::Idle;
  }
}

void TlsFlow::request_skirmish(HeroPickRecord pick) {
  if (!shows_gear_screen_button() || step_ != Step::Idle) return;
  pick_ = pick;
  gear_open_ = false;
  backs_ = 0;
  start_trip(Destination::SkirmishLobby);
  move_to(Step::LeaveTls);
}

void TlsFlow::request_configure() {
  if (!shows_lobby_button() || step_ != Step::Idle) return;
  start_trip(Destination::HeroConfiguration);
  move_to(Step::LeaveLobby);
}

bool TlsFlow::is_waiting() const {
  if (step_ == Step::AwaitMenuForLobby) return tls_.empty() || backs_ >= kMostBacks;
  return step_ == Step::Idle || step_ == Step::AwaitPicker || step_ == Step::AwaitMenuForHero;
}

MenuCall TlsFlow::pick_call(const char* callback, const std::string& argument, Step next) {
  const MenuCall call = {lobby_ + ".hero_selection_mc." + callback, argument};
  move_to(next);
  return call;
}

MenuCall TlsFlow::tick() {
  // A cover that runs out before the last callback means the next screen never came (R8).
  if (cover_frames_ > 0 && --cover_frames_ == 0 && !arriving_) step_ = Step::Idle;
  if (is_waiting() || --frames_ > 0) return {};

  switch (step_) {
    case Step::LeaveTls:
    case Step::AwaitMenuForLobby:  // Last Stand is still open: Back stopped at hero selection
      ++backs_;
      step_ = Step::AwaitMenuForLobby;
      frames_ = kRetryFrames;
      reach(0.2f);
      return {tls_ + ".OnClickBack", ""};
    case Step::OpenLobby:
      step_ = Step::AwaitPicker;
      lobby_from_button_ = true;
      reach(0.4f);
      return {menu_ + ".OnClickPrivateMatch", ""};
    case Step::SelectArmy:  // drop-down 0 is the army list
      reach(0.55f);
      return pick_call("OnSelectDropDownItem", "0;" + std::to_string(pick_.army_item), Step::SelectHero);
    case Step::SelectHero:
      reach(0.7f);
      return pick_call("OnSelectHero", std::to_string(pick_.hero_entry), Step::AcceptPicker);
    case Step::AcceptPicker:
      picker_open_ = false;  // a callback raised by the DLL is not observed
      reach(0.8f);
      arrive();
      return pick_call("OnClickAccept", "", Step::Idle);
    case Step::LeaveLobby:
      step_ = Step::AwaitMenuForHero;
      reach(0.4f);
      return {lobby_ + ".OnClickBack", ""};
    case Step::LeaveGameList:
      step_ = Step::AwaitMenuForHero;
      reach(0.5f);
      return {list_ + ".OnClickBack", ""};
    case Step::OpenHero:
      step_ = Step::Idle;
      tls_from_lobby_ = true;
      reach(0.6f);
      arrive();
      return {menu_ + ".OnClickLastStand", ""};
    default:
      return {};
  }
}
