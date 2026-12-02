#include "texture_painter.h"

#include <windows.h>

#include <cstring>

#include "dds_image.h"
#include "dll_log.h"

namespace {
D3DFORMAT format_of(DdsFormat format) {
  switch (format) {
    case DdsFormat::Dxt1:
      return D3DFMT_DXT1;
    case DdsFormat::Dxt3:
      return D3DFMT_DXT3;
    case DdsFormat::Dxt5:
      return D3DFMT_DXT5;
    default:
      return D3DFMT_A8R8G8B8;
  }
}

HMODULE own_module() {
  HMODULE module = nullptr;
  GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                     reinterpret_cast<LPCSTR>(&own_module), &module);
  return module;
}

// A managed texture holding `rows` rows of `row_bytes`.
IDirect3DTexture9* make_texture(IDirect3DDevice9* device, int width, int height, D3DFORMAT format,
                                const void* pixels, std::size_t row_bytes, unsigned rows) {
  IDirect3DTexture9* texture = nullptr;
  D3DLOCKED_RECT locked = {};
  if (FAILED(device->CreateTexture(width, height, 1, 0, format, D3DPOOL_MANAGED, &texture, nullptr))) return nullptr;
  if (FAILED(texture->LockRect(0, &locked, nullptr, 0))) {
    texture->Release();
    return nullptr;
  }
  for (unsigned row = 0; row < rows; ++row) {
    std::memcpy(static_cast<unsigned char*>(locked.pBits) + row * locked.Pitch,
                static_cast<const unsigned char*>(pixels) + row * row_bytes, row_bytes);
  }
  texture->UnlockRect(0);
  return texture;
}
}  // namespace

IDirect3DTexture9* load_packed_texture(IDirect3DDevice9* device, int resource) {
  const HMODULE module = own_module();
  const HRSRC found = FindResourceA(module, MAKEINTRESOURCEA(resource), MAKEINTRESOURCEA(10));  // RCDATA
  const HGLOBAL loaded = found ? LoadResource(module, found) : nullptr;
  const DdsImage image =
      loaded ? parse_dds(LockResource(loaded), SizeofResource(module, found)) : DdsImage();
  IDirect3DTexture9* texture =
      image.is_valid() ? make_texture(device, image.width, image.height, format_of(image.format), image.pixels,
                                      image.row_bytes, image.rows)
                       : nullptr;
  if (!texture) {
    write_log("skin: texture %d %s, drawing plain", resource, image.is_valid() ? "not created" : "not readable");
  }
  return texture;
}

TextTexture make_text_texture(IDirect3DDevice9* device, const char* text, int height) {
  HDC canvas = CreateCompatibleDC(nullptr);
  HFONT font = CreateFontA(height, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY,
                           0, "Times New Roman");
  HGDIOBJ old_font = SelectObject(canvas, font);
  SIZE size = {};
  GetTextExtentPoint32A(canvas, text, lstrlenA(text), &size);

  BITMAPINFO info = {};
  info.bmiHeader = {sizeof(BITMAPINFOHEADER), size.cx, -size.cy, 1, 32, BI_RGB};
  void* pixels = nullptr;
  HBITMAP bitmap = CreateDIBSection(canvas, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
  TextTexture result;
  if (bitmap && pixels) {
    HGDIOBJ old_bitmap = SelectObject(canvas, bitmap);
    SetBkColor(canvas, RGB(0, 0, 0));
    SetTextColor(canvas, RGB(255, 255, 255));
    TextOutA(canvas, 0, 0, text, lstrlenA(text));
    GdiFlush();
    // White letters on black: the brightness becomes the alpha.
    auto* pixel = static_cast<DWORD*>(pixels);
    for (long at = 0; at < size.cx * size.cy; ++at) pixel[at] = ((pixel[at] & 0xFF) << 24) | 0x00FFFFFF;
    result = {make_texture(device, size.cx, size.cy, D3DFMT_A8R8G8B8, pixels, size.cx * 4u, size.cy), size.cx,
              size.cy};
    SelectObject(canvas, old_bitmap);
    DeleteObject(bitmap);
  }
  SelectObject(canvas, old_font);
  DeleteObject(font);
  DeleteDC(canvas);
  return result;
}

DrawPass::DrawPass(IDirect3DDevice9* device) : device_(device) {
  IDirect3DSurface9* screen = nullptr;
  if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &screen))) return;
  D3DSURFACE_DESC size = {};
  screen->GetDesc(&size);
  width_ = size.Width;
  height_ = size.Height;
  if (SUCCEEDED(device->CreateStateBlock(D3DSBT_ALL, &saved_))) {
    device->GetRenderTarget(0, &target_);
    device->SetRenderTarget(0, screen);
    open_ = SUCCEEDED(device->BeginScene());
  }
  screen->Release();
  if (!open_) return;
  device->SetVertexShader(nullptr);
  device->SetPixelShader(nullptr);
  device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
  const struct { D3DRENDERSTATETYPE state; DWORD value; } states[] = {
      {D3DRS_ZENABLE, FALSE},          {D3DRS_ALPHABLENDENABLE, TRUE},     {D3DRS_SRCBLEND, D3DBLEND_SRCALPHA},
      {D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA}, {D3DRS_BLENDOP, D3DBLENDOP_ADD}, {D3DRS_ALPHATESTENABLE, FALSE},
      {D3DRS_SCISSORTESTENABLE, FALSE}, {D3DRS_STENCILENABLE, FALSE},      {D3DRS_FOGENABLE, FALSE},
      {D3DRS_LIGHTING, FALSE},          {D3DRS_CULLMODE, D3DCULL_NONE},    {D3DRS_SRGBWRITEENABLE, FALSE},
      {D3DRS_COLORWRITEENABLE, 0xF},    {D3DRS_SEPARATEALPHABLENDENABLE, FALSE}};
  for (const auto& each : states) device->SetRenderState(each.state, each.value);
  device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
  device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
  device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
  device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
  device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
  device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
  device->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
}

DrawPass::~DrawPass() {
  if (open_) device_->EndScene();
  if (target_) {
    device_->SetRenderTarget(0, target_);
    target_->Release();
  }
  if (saved_) {
    saved_->Apply();
    saved_->Release();
  }
}

void DrawPass::draw(IDirect3DTexture9* texture, const TexturedQuad& quad, D3DCOLOR colour) {
  if (!open_) return;
  const DWORD op = texture ? D3DTOP_MODULATE : D3DTOP_SELECTARG2;
  device_->SetTexture(0, texture);
  device_->SetTextureStageState(0, D3DTSS_COLOROP, op);
  device_->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
  device_->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
  device_->SetTextureStageState(0, D3DTSS_ALPHAOP, op);
  device_->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
  device_->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

  struct Corner { float x, y, z, w; D3DCOLOR colour; float u, v; };
  const float l = quad.screen.left - 0.5f, t = quad.screen.top - 0.5f;
  const float r = quad.screen.right - 0.5f, b = quad.screen.bottom - 0.5f;
  const Corner corners[] = {{l, t, 0, 1, colour, quad.texture.left, quad.texture.top},
                            {r, t, 0, 1, colour, quad.texture.right, quad.texture.top},
                            {l, b, 0, 1, colour, quad.texture.left, quad.texture.bottom},
                            {r, b, 0, 1, colour, quad.texture.right, quad.texture.bottom}};
  device_->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, corners, sizeof(Corner));
}

void DrawPass::draw_text(const TextTexture& text, float centre_x, float centre_y, D3DCOLOR colour) {
  if (!text.texture) return;
  const float left = static_cast<float>(static_cast<int>(centre_x - text.width / 2.0f));
  const float top = static_cast<float>(static_cast<int>(centre_y - text.height / 2.0f));
  draw(text.texture, {{left, top, left + text.width, top + text.height}, {0, 0, 1, 1}}, colour);
}
