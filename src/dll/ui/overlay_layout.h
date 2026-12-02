#pragma once

#include <array>

// Where the DLL's drawings go, in back-buffer pixels, and which part of their texture they show
// (spec ui/menu-skin). No Direct3D here.
struct ScreenRect {
  float left, top, right, bottom;
};

struct TexturedQuad {
  ScreenRect screen;
  ScreenRect texture;  // 0 to 1
};

struct LoadingLayout {
  float title_centre_y;
  float title_height;
  TexturedQuad track;
  TexturedQuad fill;
};

// A message in the middle of the screen with its "Close" button.
struct NoticeLayout {
  ScreenRect panel;
  float text_centre_y;
  float text_height;
  ScreenRect close;
};

NoticeLayout lay_out_notice(int width, int height);
// A button of the bottom row, centred at `centre_x` (a fraction of the width).
ScreenRect place_button(int width, int height, float centre_x);
// Where the game draws the TLS gear screen's own "Ready" (spec ui/tls-flow R10).
ScreenRect place_stock_ready(int width, int height);
// Left end, stretched middle, right end.
std::array<TexturedQuad, 3> lay_out_button(const ScreenRect& area);
LoadingLayout lay_out_loading(int width, int height, float progress);
bool contains(const ScreenRect& area, float x, float y);
