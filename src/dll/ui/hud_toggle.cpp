#include "hud_toggle.h"

bool HudToggle::is_peeked(float x, float y, const ScreenRect& button) {
  const bool over = contains(button, x, y);
  if (!over) ignores_pointing_ = false;
  return over && !ignores_pointing_;
}

bool HudToggle::press(float x, float y, const ScreenRect& button) {
  pressed_ = contains(button, x, y);
  return pressed_;
}

bool HudToggle::release(float x, float y, const ScreenRect& button) {
  if (!pressed_) return false;  // the press was the game's, so is the release
  pressed_ = false;
  if (contains(button, x, y)) {
    kept_ = !kept_;
    ignores_pointing_ = !kept_;
  }
  return true;
}
