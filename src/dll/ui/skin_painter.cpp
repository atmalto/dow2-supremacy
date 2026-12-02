#include "skin_painter.h"

#include <map>
#include <string>
#include <utility>

#include "texture_painter.h"
#include "ui_textures.h"

namespace {
constexpr D3DCOLOR kLabel = 0xFFE6F0E8;
constexpr D3DCOLOR kLitLabel = 0xFFFFFFFF;
constexpr D3DCOLOR kPlainFace = 0xFF1E2630;
constexpr D3DCOLOR kTrack = 0xFF283840;
constexpr D3DCOLOR kFill = 0xFF40FFC0;  // the glow of the game's buttons, over the grey strip
constexpr D3DCOLOR kShadow = 0xD0000000;
constexpr D3DCOLOR kDim = 0xA0000000;
constexpr D3DCOLOR kPanel = 0xFF0E181C;
constexpr D3DCOLOR kPanelEdge = 0xFF2E9C80;

struct Skin {
  IDirect3DDevice9* owner = nullptr;
  IDirect3DTexture9* face = nullptr;
  IDirect3DTexture9* hover = nullptr;
  IDirect3DTexture9* bar = nullptr;
  std::map<std::pair<std::string, int>, TextTexture> texts;
} skin;

// The textures of this device, made on first use.
Skin& skin_of(IDirect3DDevice9* device) {
  if (skin.owner != device) {
    skin = Skin();
    skin.owner = device;
    skin.face = load_packed_texture(device, SUP_BUTTON_FACE);
    skin.hover = load_packed_texture(device, SUP_BUTTON_HOVER);
    skin.bar = load_packed_texture(device, SUP_LOADING_BAR);
  }
  return skin;
}

const TextTexture& text_of(Skin& from, const char* text, int height) {
  TextTexture& made = from.texts[{text, height}];
  if (!made.texture) made = make_text_texture(from.owner, text, height);
  return made;
}

// One button anywhere on the screen, its label over a slight drop shadow (R8).
void paint_button(Skin& from, DrawPass& pass, const ScreenRect& area, const char* label, int cursor_x, int cursor_y) {
  const bool lit = contains(area, static_cast<float>(cursor_x), static_cast<float>(cursor_y));
  if (from.face) {
    for (const TexturedQuad& slice : lay_out_button(area)) pass.draw(from.face, slice);
    if (lit && from.hover) {
      for (const TexturedQuad& slice : lay_out_button(area)) pass.draw(from.hover, slice);
    }
  } else {
    pass.draw(nullptr, {area, {0, 0, 1, 1}}, kPlainFace);
  }
  const int height = static_cast<int>((area.bottom - area.top) * 0.34f);
  const TextTexture& text = text_of(from, label, height);
  const float centre_x = (area.left + area.right) / 2;
  const float centre_y = (area.top + area.bottom) / 2;
  const float drop = height / 14.0f < 1.0f ? 1.0f : height / 14.0f;
  pass.draw_text(text, centre_x + drop, centre_y + drop, kShadow);
  pass.draw_text(text, centre_x, centre_y, lit ? kLitLabel : kLabel);
}
}  // namespace

ScreenRect draw_skinned_button(IDirect3DDevice9* device, const char* label, float centre_x, int cursor_x,
                               int cursor_y) {
  Skin& from = skin_of(device);
  DrawPass pass(device);
  const ScreenRect area = place_button(pass.width(), pass.height(), centre_x);
  paint_button(from, pass, area, label, cursor_x, cursor_y);
  return area;
}

ScreenRect draw_notice(IDirect3DDevice9* device, const char* text, int cursor_x, int cursor_y) {
  Skin& from = skin_of(device);
  DrawPass pass(device);
  const NoticeLayout layout = lay_out_notice(pass.width(), pass.height());
  const ScreenRect screen = {0, 0, static_cast<float>(pass.width()), static_cast<float>(pass.height())};
  const ScreenRect& panel = layout.panel;
  const float edge = pass.height() / 480.0f;
  const ScreenRect inside = {panel.left + edge, panel.top + edge, panel.right - edge, panel.bottom - edge};
  pass.draw(nullptr, {screen, {0, 0, 1, 1}}, kDim);
  pass.draw(nullptr, {panel, {0, 0, 1, 1}}, kPanelEdge);
  pass.draw(nullptr, {inside, {0, 0, 1, 1}}, kPanel);
  pass.draw_text(text_of(from, text, static_cast<int>(layout.text_height)), (panel.left + panel.right) / 2,
                 layout.text_centre_y, kLabel);
  paint_button(from, pass, layout.close, "Close", cursor_x, cursor_y);
  return layout.close;
}

void draw_loading_screen(IDirect3DDevice9* device, Destination destination, float progress) {
  Skin& from = skin_of(device);
  IDirect3DSurface9* screen = nullptr;
  if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &screen))) return;
  device->ColorFill(screen, nullptr, D3DCOLOR_XRGB(0, 0, 0));
  screen->Release();

  DrawPass pass(device);
  const LoadingLayout layout = lay_out_loading(pass.width(), pass.height(), progress);
  pass.draw_text(text_of(from, loading_title(destination), static_cast<int>(layout.title_height)),
                 pass.width() / 2.0f, layout.title_centre_y, kLabel);
  // Without the strip the same rectangles are drawn flat.
  pass.draw(from.bar, layout.track, kTrack);
  pass.draw(from.bar, layout.fill, kFill);
}
