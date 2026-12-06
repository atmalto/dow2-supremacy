#include "held_pick.h"

void HeldPick::hold(int entry) {
  held_ = true;
  entry_ = entry;
}

HeldOutcome HeldPick::press(GearButton button) {
  if (!held_) return HeldOutcome::Nothing;
  held_ = false;
  return button == GearButton::Ready ? HeldOutcome::RunAccept : HeldOutcome::DropAccept;
}

HeldOutcome HeldPick::lose() {
  if (!held_) return HeldOutcome::Nothing;
  held_ = false;
  return HeldOutcome::DropAccept;
}
