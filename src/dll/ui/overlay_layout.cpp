#include "overlay_layout.h"

namespace {
// btn_back.dds: its size and the ends that must keep their shape (the right one holds the chamfer).
constexpr float kFaceWidth = 408.0f;
constexpr float kFaceHeight = 116.0f;
constexpr float kLeftEnd = 48.0f;
constexpr float kRightEnd = 72.0f;
// Of the back buffer's height: the game's own bottom button row.
constexpr float kButtonHeight = 0.070f;
constexpr float kButtonRowY = 0.944f;
constexpr float kButtonAspect = 4.6f;
}  // namespace

ScreenRect place_button(int width, int height, float centre_x) {
  const float tall = height * kButtonHeight;
  const float wide = tall * kButtonAspect;
  const float left = width * centre_x - wide / 2;
  const float top = height * kButtonRowY - tall / 2;
  return {left, top, left + wide, top + tall};
}

ScreenRect place_stock_ready(int width, int height) {
  // The movie keeps its shape with the height and stays centred.
  const float centre_x = width / 2.0f + height * 0.505f;
  const float half_wide = height * 0.170f;
  return {centre_x - half_wide, height * 0.905f, centre_x + half_wide, height * 0.980f};
}

std::array<TexturedQuad, 3> lay_out_button(const ScreenRect& area) {
  const float scale = (area.bottom - area.top) / kFaceHeight;
  const float first = area.left + kLeftEnd * scale;
  const float second = area.right - kRightEnd * scale;
  const float u_first = kLeftEnd / kFaceWidth;
  const float u_second = 1.0f - kRightEnd / kFaceWidth;
  return {{{{area.left, area.top, first, area.bottom}, {0.0f, 0.0f, u_first, 1.0f}},
           {{first, area.top, second, area.bottom}, {u_first, 0.0f, u_second, 1.0f}},
           {{second, area.top, area.right, area.bottom}, {u_second, 0.0f, 1.0f, 1.0f}}}};
}

LoadingLayout lay_out_loading(int width, int height, float progress) {
  const float done = progress < 0.0f ? 0.0f : progress > 1.0f ? 1.0f : progress;
  const float wide = width * 0.35f;
  const float tall = height * 0.012f;
  const float left = (width - wide) / 2;
  const float top = height * 0.53f;
  LoadingLayout layout;
  layout.title_centre_y = height * 0.47f;
  layout.title_height = height * 0.040f;
  layout.track = {{left, top, left + wide, top + tall}, {0.0f, 0.0f, 1.0f, 1.0f}};
  layout.fill = {{left, top, left + wide * done, top + tall}, {0.0f, 0.0f, done, 1.0f}};
  return layout;
}

NoticeLayout lay_out_notice(int width, int height) {
  // Sized from the height, but never wider than the screen.
  const float wide = width * 0.9f < height * 1.0f ? width * 0.9f : height * 1.0f;
  const float tall = height * 0.22f;
  const float left = (width - wide) / 2;
  const float top = (height - tall) / 2;
  const float button_tall = height * kButtonHeight;
  const float button_wide = button_tall * kButtonAspect;
  const float button_left = (width - button_wide) / 2;
  const float button_top = top + tall - button_tall - tall * 0.10f;
  NoticeLayout layout;
  layout.panel = {left, top, left + wide, top + tall};
  layout.text_centre_y = top + tall * 0.30f;
  layout.text_height = wide * 0.026f;
  layout.close = {button_left, button_top, button_left + button_wide, button_top + button_tall};
  return layout;
}

bool contains(const ScreenRect& area, float x, float y) {
  return x >= area.left && x < area.right && y >= area.top && y < area.bottom;
}
