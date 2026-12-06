#pragma once

// The picker's "Ready" while the gear screen is up (spec ui/lobby-gear R47-R50). No game access.

enum class GearButton { Ready, Back };

// What to do about the held accept after a gear screen button.
enum class HeldOutcome {
  Nothing,
  RunAccept,   // give the pick to the lobby now
  DropAccept   // the pick never reaches the lobby
};

class HeldPick {
 public:
  // The game's accept is held; `entry` is what it hands the lobby when it runs (R47).
  void hold(int entry);
  bool is_held() const { return held_; }
  int entry() const { return entry_; }
  // A button of the gear screen was used: "Ready" runs the accept (R48), "Back" drops it (R49). Either ends the hold.
  HeldOutcome press(GearButton button);
  // The lobby is gone (R50).
  HeldOutcome lose();

 private:
  bool held_ = false;
  int entry_ = 0;
};
