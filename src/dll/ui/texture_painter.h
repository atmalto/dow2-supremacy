#pragma once

#include <d3d9.h>

#include "overlay_layout.h"

// Alpha-blended 2D drawing over the game's frame (spec ui/menu-skin). Textures are managed, so they survive device
// resets.

// A texture from one of the DLL's packed .dds resources; nullptr, with the reason logged, if it cannot be made.
IDirect3DTexture9* load_packed_texture(IDirect3DDevice9* device, int resource);

// A line of white text on nothing, `height` pixels tall.
struct TextTexture {
  IDirect3DTexture9* texture = nullptr;
  int width = 0;
  int height = 0;
};
TextTexture make_text_texture(IDirect3DDevice9* device, const char* text, int height);

// Draws onto the back buffer while it lives; the game's render state is put back afterwards.
class DrawPass {
 public:
  explicit DrawPass(IDirect3DDevice9* device);
  ~DrawPass();
  DrawPass(const DrawPass&) = delete;
  DrawPass& operator=(const DrawPass&) = delete;
  bool is_open() const { return open_; }
  int width() const { return width_; }
  int height() const { return height_; }
  // `colour` multiplies the texture; without a texture it is the fill.
  void draw(IDirect3DTexture9* texture, const TexturedQuad& quad, D3DCOLOR colour = 0xFFFFFFFF);
  void draw_text(const TextTexture& text, float centre_x, float centre_y, D3DCOLOR colour = 0xFFFFFFFF);

 private:
  IDirect3DDevice9* device_;
  IDirect3DStateBlock9* saved_ = nullptr;
  IDirect3DSurface9* target_ = nullptr;
  int width_ = 0;
  int height_ = 0;
  bool open_ = false;
};
