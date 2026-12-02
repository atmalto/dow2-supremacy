#pragma once

#include "overlay_layout.h"

// Which view of the match panel the cursor and clicks ask for (spec ui/match-hud R11, R12). No Windows here.
class HudToggle {
 public:
  // Whether pointing at (x, y) shows the expanded panel without it being kept.
  bool is_peeked(float x, float y, const ScreenRect& button);
  // True when the press or release belongs to the button, so the game must not get it.
  bool press(float x, float y, const ScreenRect& button);
  bool release(float x, float y, const ScreenRect& button);
  bool is_kept_expanded() const { return kept_; }

 private:
  bool kept_ = false;
  bool pressed_ = false;
  bool ignores_pointing_ = false;  // just minimized by a click, until the cursor leaves
};
