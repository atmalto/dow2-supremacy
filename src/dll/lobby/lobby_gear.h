#pragma once

// The Last Stand gear screen over the skirmish lobby (spec ui/lobby-gear). No game access: what happened comes in,
// what to do comes out.

// What is to be done this frame.
enum class GearStep {
  None,
  Dismiss,  // the lobby is gone under it: take it down
  Closed,   // the player closed it: send the heroes again
  Release   // deactivate the Last Stand data
};

// The steps at which the screen's wargear is saved (spec loadout/wargear-save R1).
constexpr bool saves_wargear(GearStep step) { return step == GearStep::Closed || step == GearStep::Dismiss; }

class LobbyGear {
 public:
  // An opening was tried, right after the player's "Ready" (R4).
  void opened(bool succeeded);
  // Once per frame: whether a lobby is up, whether the gear screen shows.
  GearStep tick(bool lobby_open, bool screen_visible);
  bool is_shown() const { return state_ == State::Showing; }

  // The data stays active this long after the screen closes. The save itself is made at the closing (saves_wargear).
  static constexpr int kReleaseFrames = 60;

 private:
  enum class State { Idle, Showing, Releasing };

  void move_to(State state, int frames = 0);

  State state_ = State::Idle;
  int frames_ = 0;
};
