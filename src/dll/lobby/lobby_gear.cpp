#include "lobby_gear.h"

void LobbyGear::move_to(State state, int frames) {
  state_ = state;
  frames_ = frames;
}

GearStep LobbyGear::tick(bool lobby_open, bool screen_visible) {
  switch (state_) {
    case State::Showing:
      if (lobby_open && screen_visible) return GearStep::None;
      move_to(State::Releasing, kReleaseFrames);
      return lobby_open ? GearStep::Closed : GearStep::Dismiss;
    case State::Releasing:
      if (--frames_ > 0) return GearStep::None;
      move_to(State::Idle);
      return GearStep::Release;
    default:
      return GearStep::None;
  }
}

void LobbyGear::opened(bool succeeded) {
  if (succeeded) {
    move_to(State::Showing);
  } else {
    move_to(State::Releasing, kReleaseFrames);
  }
}
