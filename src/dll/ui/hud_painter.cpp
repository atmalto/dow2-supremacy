#include "hud_painter.h"

#include <map>
#include <mutex>
#include <string>
#include <utility>

#include "dll_log.h"
#include "hud_layout.h"
#include "hud_toggle.h"
#include "print_hook.h"
#include "texture_painter.h"

namespace {
// The clock makes a new text every second, so the cache is emptied once it grows past this.
constexpr std::size_t kMostTexts = 128;

class HudTexts {
 public:
  const TextTexture& find_or_make(IDirect3DDevice9* device, const std::string& text, int height) {
    if (device != device_ || textures_.size() >= kMostTexts) release_all();
    device_ = device;
    TextTexture& made = textures_[{text, height}];
    if (!made.texture) made = make_text_texture(device, text.c_str(), height);
    return made;
  }

 private:
  void release_all() {
    for (auto& each : textures_) {
      if (each.second.texture) each.second.texture->Release();
    }
    textures_.clear();
  }

  IDirect3DDevice9* device_ = nullptr;
  std::map<std::pair<std::string, int>, TextTexture> textures_;
};

std::mutex guard;  // clicks arrive with the window's messages, drawing on Present
HudToggle toggle;
ScreenRect button = {};  // where it was last drawn

float centre_of(const HudText& text, const TextTexture& drawn) {
  if (text.align == HudAlign::Left) return text.x + drawn.width / 2.0f;
  if (text.align == HudAlign::Right) return text.x - drawn.width / 2.0f;
  return text.x;
}

HudView choose_view(int width, int height, int cursor_x, int cursor_y) {
  const std::lock_guard<std::mutex> lock(guard);
  button = place_hud_button(width, height);
  const bool peeked = toggle.is_peeked(static_cast<float>(cursor_x), static_cast<float>(cursor_y), button);
  if (toggle.is_kept_expanded()) return HudView::Kept;
  return peeked ? HudView::Peeked : HudView::Minimized;
}
}  // namespace

void draw_match_hud(IDirect3DDevice9* device, int cursor_x, int cursor_y) {
  HudRecord record;
  if (!read_live_hud(record)) return;
  static bool drawn_once = false;
  if (!drawn_once) write_log("match panel: drawing");
  drawn_once = true;

  static HudTexts texts;
  DrawPass pass(device);
  if (!pass.is_open()) return;
  const HudView view = choose_view(pass.width(), pass.height(), cursor_x, cursor_y);
  const HudLayout layout = lay_out_hud(pass.width(), pass.height(), record, view);
  for (const HudFill& fill : layout.fills) pass.draw(nullptr, {fill.area, {0, 0, 1, 1}}, fill.colour);
  for (const HudText& text : layout.texts) {
    const TextTexture& drawn = texts.find_or_make(device, text.text, static_cast<int>(text.height + 0.5f));
    pass.draw_text(drawn, centre_of(text, drawn), text.y, text.colour);
  }
}

bool press_match_hud(int x, int y) {
  HudRecord record;
  if (!read_live_hud(record)) return false;  // no panel, no button
  const std::lock_guard<std::mutex> lock(guard);
  return toggle.press(static_cast<float>(x), static_cast<float>(y), button);
}

bool release_match_hud(int x, int y) {
  const std::lock_guard<std::mutex> lock(guard);
  return toggle.release(static_cast<float>(x), static_cast<float>(y), button);
}
