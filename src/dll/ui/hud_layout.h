#pragma once

#include <string>
#include <vector>

#include "hud_feed.h"
#include "overlay_layout.h"

// What the top panel looks like for a screen size and the match's numbers (spec ui/match-hud). No Direct3D here.
struct HudFill {
  ScreenRect area;
  unsigned long colour;  // ARGB
};

enum class HudAlign { Left, Centre, Right };

struct HudText {
  std::string text;
  float x, y;     // the anchor `align` refers to, and the text's middle
  float height;
  unsigned long colour;
  HudAlign align;
};

struct HudLayout {
  ScreenRect panel;
  std::vector<HudFill> fills;  // drawn in order, the background first
  std::vector<HudText> texts;
};

// Peeked: expanded only while pointed at; Kept: expanded by a click (R10, R11).
enum class HudView { Minimized, Peeked, Kept };

constexpr unsigned long kHudMine = 0xFF3C9BE8;
constexpr unsigned long kHudTheirs = 0xFFE0483F;
constexpr unsigned long kHudEmpty = 0xFF4A4D52;

// The button that switches views, at the same spot in all of them (R11).
ScreenRect place_hud_button(int width, int height);
HudLayout lay_out_hud(int width, int height, const HudRecord& record, HudView view = HudView::Kept);
