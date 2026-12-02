#pragma once

#include <string>

// A menu callback to raise; no callback when the path is empty.
struct MenuCall {
  std::string path;
  std::string argument;
};

// What the lobby's "Select Hero" screen has to select: the army's place in its drop-down and the hero's entry in
// that army's list. Without an army the screen's preselection stands.
struct HeroPickRecord {
  int army_item = -1;
  int hero_entry = -1;
  bool is_chosen() const { return army_item >= 0; }
};

// Where a covered trip is going.
enum class Destination { SkirmishLobby, HeroConfiguration };

// What the loading screen says on the way there (menu-skin R3).
const char* loading_title(Destination destination);

// Which of the game's buttons was kept from it, if the notice for one is up.
enum class Notice { None, SelectHero, LastStandReady };

// What that notice says (ui/tls-flow R9, R10).
const char* notice_text(Notice notice);

// Takes the DLL's two buttons from the TLS gear screen to the skirmish lobby and back to hero selection, by
// naming the menu callbacks to raise (specs ui/tls-flow, tls/hero-flow). No game access: commands seen and frames
// passed come in.
class TlsFlow {
 public:
  // An FSCommand the front end raised, as it names it. True when the game must not handle it (ui/tls-flow R7, R9).
  bool observe(const std::string& name, const std::string& argument);
  // Call once per frame. Returns the callback to raise now.
  MenuCall tick();
  // The "Play Supremacy" button on the gear screen.
  void request_skirmish(HeroPickRecord pick = HeroPickRecord());
  // The "Configure Supremacy Hero" button on the lobby.
  void request_configure();
  // The screens between the TLS and the lobby are to be hidden (ui/tls-flow R8).
  bool is_covered() const { return cover_frames_ > 0; }
  Destination destination() const { return destination_; }
  // How much of the covered trip is done, 0 to 1 (menu-skin R4).
  float progress() const;
  Notice notice() const { return notice_; }
  bool is_notice_shown() const { return notice_ != Notice::None; }
  void close_notice() { notice_ = Notice::None; }
  bool is_gear_screen_shown() const { return !tls_.empty() && gear_open_; }
  // The gear screen's own "Ready" is to be kept from the game: Last Stand was entered from a lobby (R10).
  bool is_gear_ready_blocked() const { return tls_from_lobby_ && is_gear_screen_shown() && step_ == Step::Idle; }
  void click_blocked_ready() {
    if (is_gear_ready_blocked()) notice_ = Notice::LastStandReady;
  }
  // The lobby's map and player slots, with no "Select Hero" over them.
  bool is_setup_screen_shown() const { return !lobby_.empty() && !picker_open_; }
  bool is_in_lobby() const { return !lobby_.empty(); }
  // A -supremacy start: the two buttons are not offered and nothing of this flow starts (ui/lobby-gear R7, R23).
  void switch_off() { off_ = true; }
  bool shows_lobby_button() const { return !off_ && is_setup_screen_shown(); }
  bool shows_gear_screen_button() const { return !off_ && is_gear_screen_shown(); }

 private:
  enum class Step {
    Idle,
    LeaveTls,
    AwaitMenuForLobby,
    OpenLobby,
    AwaitPicker,
    SelectArmy,
    SelectHero,
    AcceptPicker,
    LeaveLobby,
    AwaitMenuForHero,
    LeaveGameList,  // a public lobby's Back stops at the public game list
    OpenHero
  };

  // A screen needs some frames after it appears before it takes a callback.
  static constexpr int kSettleFrames = 60;
  // Frames to wait for Last Stand to close before Back is raised once more.
  static constexpr int kRetryFrames = 300;
  static constexpr int kMostBacks = 2;
  // The cover's longest stay, and its stay after the last callback.
  static constexpr int kMostCoveredFrames = 1800;
  static constexpr int kArrivalFrames = 90;
  static constexpr int kFullBarFrames = 15;  // the bar is seen full before the cover comes off

  void start_trip(Destination destination);
  void reach(float done);
  // The last callback was raised: the bar runs to the end while the screen settles.
  void arrive();

  void move_to(Step step);
  void observe_movie(const std::string& name, const std::string& argument);
  void observe_command(const std::string& name);
  void observe_picker(const std::string& name);
  void close_lobby();
  void open_picker();
  bool is_own_slot_click(const std::string& name, const std::string& argument) const;
  bool is_blocked_select_hero(const std::string& name) const;  bool is_waiting() const;
  bool is_picking() const;
  // A call on the lobby's "Select Hero", then `next` once the screen has settled.
  MenuCall pick_call(const char* callback, const std::string& argument, Step next);

  HeroPickRecord pick_;
  Step step_ = Step::Idle;
  int frames_ = 0;
  int backs_ = 0;
  int cover_frames_ = 0;
  Destination destination_ = Destination::SkirmishLobby;
  float done_ = 0.0f;  // by the callbacks raised so far
  bool arriving_ = false;
  bool gear_open_ = false;
  bool picker_open_ = false;
  bool off_ = false;
  bool lobby_from_button_ = false;  // "Play Supremacy" opened the lobby now shown
  bool tls_from_lobby_ = false;     // the Last Stand visit now on was raised from a lobby
  Notice notice_ = Notice::None;
  std::string tls_, lobby_, menu_;  // panel paths of the open movies, "" when closed
  std::string list_;                // the public game list's, set while the way back goes through it
};
