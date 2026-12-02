#include "menu_buttons.h"

#include <d3d9.h>
#include <windows.h>

#include <atomic>

#include "code_patch.h"
#include "dll_log.h"
#include "hud_painter.h"
#include "menu_hooks.h"
#include "skin_painter.h"

namespace {
constexpr int kCreateDeviceSlot = 16;
// The renderer's own call of IDirect3DSwapChain9::Present (Spooge.dll, eax = the chain):
// mov ecx, [eax]; mov edx, [ecx+0Ch]; push 0 (five times); push eax; call edx.
constexpr std::size_t kPresentCall = 0x16E67;
constexpr unsigned char kPresentCallBytes[] = {0x8B, 0x08, 0x8B, 0x51, 0x0C, 0x6A, 0x00};
constexpr std::size_t kPresentCallPatched = 5;  // the two movs

using CreateDevice = HRESULT(__stdcall*)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*,
                                         IDirect3DDevice9**);

CreateDevice stock_create_device = nullptr;
const void* resume_present = nullptr;
WNDPROC stock_window_proc = nullptr;
HWND game_window = nullptr;
SIZE back_buffer = {};
ScreenRect notice_close = {};  // in back buffer pixels, once the notice has been drawn
// Where the mouse last was, in window coordinates; nowhere until it moves.
std::atomic<LPARAM> cursor{MAKELPARAM(-1, -1)};

struct ScreenButton {
  const char* label;
  float centre_x;  // of the back buffer, in a gap between the screen's own buttons
  bool (*is_shown)();
  void (*click)();
  ScreenRect area = {};  // in back buffer pixels
  bool drawn_once = false;
};

ScreenButton buttons[] = {
    {"Configure Supremacy Hero", 0.408f, &is_skirmish_lobby_open, &request_hero_configuration},
    {"Play Supremacy", 0.5f, &is_tls_gear_screen_open, &request_skirmish_lobby},
};

template <typename Function>
Function replace_slot(void* object, int slot, Function replacement) {
  void** table = *static_cast<void***>(object);
  Function stock = reinterpret_cast<Function>(table[slot]);
  if (stock == replacement) return nullptr;
  DWORD protection = 0;
  if (!VirtualProtect(&table[slot], sizeof(void*), PAGE_EXECUTE_READWRITE, &protection)) return nullptr;
  table[slot] = reinterpret_cast<void*>(replacement);
  VirtualProtect(&table[slot], sizeof(void*), protection, &protection);
  return stock;
}

// One line the first time each stage is reached, to tell where drawing stops.
void log_once(bool& done, const char* text) {
  if (!done) write_log("%s", text);
  done = true;
}

// A window position in back buffer pixels; off screen while the window has no size.
POINT to_back_buffer(HWND window, LPARAM position) {
  RECT client = {};
  if (!GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0) return {-1, -1};
  return {MulDiv(static_cast<short>(LOWORD(position)), back_buffer.cx, client.right),
          MulDiv(static_cast<short>(HIWORD(position)), back_buffer.cy, client.bottom)};
}

void read_back_buffer_size(IDirect3DDevice9* device) {
  IDirect3DSurface9* screen = nullptr;
  if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &screen))) return;
  D3DSURFACE_DESC size = {};
  screen->GetDesc(&size);
  back_buffer = {static_cast<LONG>(size.Width), static_cast<LONG>(size.Height)};
  screen->Release();
}

void draw_on_present(IDirect3DDevice9* device) {
  if (is_menu_covered()) {
    draw_loading_screen(device, covered_destination(), covered_progress());
    return;
  }
  read_back_buffer_size(device);
  const POINT at = to_back_buffer(game_window, cursor);
  draw_match_hud(device, at.x, at.y);  // spec ui/match-hud
  const Notice notice = open_notice();
  const bool noticed = notice != Notice::None;
  for (ScreenButton& button : buttons) {
    if (!button.is_shown()) continue;
    if (!button.drawn_once) write_log("button: drawing %s", button.label);
    button.drawn_once = true;
    // Under the notice nothing lights up.
    button.area = draw_skinned_button(device, button.label, button.centre_x, noticed ? -1 : at.x, at.y);
  }
  if (noticed) notice_close = draw_notice(device, notice_text(notice), at.x, at.y);
}

void __stdcall draw_before_present(IDirect3DSwapChain9* chain) {
  static bool presented = false;
  log_once(presented, "button: the game presents through the swap chain");
  IDirect3DDevice9* device = nullptr;
  if (SUCCEEDED(chain->GetDevice(&device))) {
    draw_on_present(device);
    device->Release();
  }
}

// Draws, then does what the two replaced instructions did. Direct3D's own table stays as the game and Steam's overlay
// left it: with our function in it, the overlay hooked that too and the two called each other until the stack ran out.
__declspec(naked) void on_present_call() {
  __asm {
    pushfd
    pushad
    push eax
    call draw_before_present
    popad
    popfd
    mov ecx, [eax]
    mov edx, [ecx + 0Ch]
    jmp resume_present
  }
}

// The shown button at a window position, or nullptr.
ScreenButton* button_at(HWND window, LPARAM position) {
  const POINT at = to_back_buffer(window, position);
  for (ScreenButton& button : buttons) {
    if (button.is_shown() && contains(button.area, static_cast<float>(at.x), static_cast<float>(at.y))) return &button;
  }
  return nullptr;
}

LRESULT CALLBACK window_proc_with_button(HWND window, UINT message, WPARAM wide, LPARAM position) {
  if (message == WM_MOUSEMOVE) cursor = position;
  const bool is_press = message == WM_LBUTTONDOWN || message == WM_LBUTTONDBLCLK;
  if (is_press || message == WM_LBUTTONUP) {
    if (is_menu_covered()) return 0;  // nothing hidden takes a click
    const POINT on_panel = to_back_buffer(window, position);  // spec ui/match-hud R11
    if (is_press ? press_match_hud(on_panel.x, on_panel.y) : release_match_hud(on_panel.x, on_panel.y)) return 0;
    if (open_notice() != Notice::None) {  // nothing under the notice takes one either
      const POINT at = to_back_buffer(window, position);
      const bool closes = contains(notice_close, static_cast<float>(at.x), static_cast<float>(at.y));
      if (message == WM_LBUTTONUP && closes) request_notice_close();
      return 0;
    }
    if (is_gear_ready_blocked()) {  // the stock button never sees the press (ui/tls-flow R10)
      const POINT at = to_back_buffer(window, position);
      const ScreenRect ready = place_stock_ready(back_buffer.cx, back_buffer.cy);
      if (contains(ready, static_cast<float>(at.x), static_cast<float>(at.y))) {
        if (message == WM_LBUTTONUP) report_blocked_ready_click();
        return 0;
      }
    }
    if (ScreenButton* button = button_at(window, position)) {
      if (message == WM_LBUTTONUP) button->click();
      return 0;  // the screen under the button does not get the click
    }
  }
  return CallWindowProcA(stock_window_proc, window, message, wide, position);
}

HRESULT __stdcall create_device_with_button(IDirect3D9* direct3d, UINT adapter, D3DDEVTYPE type, HWND focus,
                                            DWORD behaviour, D3DPRESENT_PARAMETERS* parameters,
                                            IDirect3DDevice9** device) {
  const HRESULT result = stock_create_device(direct3d, adapter, type, focus, behaviour, parameters, device);
  if (FAILED(result)) return result;
  const HWND window = parameters && parameters->hDeviceWindow ? parameters->hDeviceWindow : focus;
  if (window && !stock_window_proc) {
    game_window = window;
    stock_window_proc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&window_proc_with_button)));
  }
  write_log("button: attached to the game's device");
  return result;
}

using CreateDirect3D = IDirect3D9*(__stdcall*)(UINT);
CreateDirect3D stock_create_direct3d = nullptr;

// Windows' compatibility shim rewrites CreateDevice inside every Direct3DCreate9, so ours goes in after it.
IDirect3D9* __stdcall create_direct3d_with_button(UINT version) {
  IDirect3D9* direct3d = stock_create_direct3d(version);
  if (direct3d) {
    const CreateDevice stock = replace_slot<CreateDevice>(direct3d, kCreateDeviceSlot, &create_device_with_button);
    if (stock) stock_create_device = stock;
    write_log("button: Direct3D created, waiting for the game's device");
  }
  return direct3d;
}
}  // namespace

const char* install_menu_buttons() {
  // The renderer is the module that creates Direct3D; its import of d3d9.dll is redirected.
  const HMODULE renderer = GetModuleHandleA("Spooge.dll");
  if (!renderer) return "the renderer is not loaded";
  unsigned char* const present = reinterpret_cast<unsigned char*>(renderer) + kPresentCall;
  if (!has_code_bytes(present, kPresentCallBytes, sizeof(kPresentCallBytes))) {
    return "unexpected bytes at the renderer's present call";
  }
  resume_present = present + kPresentCallPatched;
  if (!patch_code_with_jump(present, kPresentCallPatched, reinterpret_cast<const void*>(&on_present_call))) {
    return "cannot write the renderer's code";
  }
  void** entry = find_import(renderer, "d3d9.dll", "Direct3DCreate9");
  if (!entry) return "the renderer does not import Direct3DCreate9";
  stock_create_direct3d = reinterpret_cast<CreateDirect3D>(*entry);
  DWORD protection = 0;
  if (!VirtualProtect(entry, sizeof(*entry), PAGE_READWRITE, &protection)) return "cannot write the import";
  *entry = reinterpret_cast<void*>(&create_direct3d_with_button);
  VirtualProtect(entry, sizeof(*entry), protection, &protection);
  return nullptr;
}
