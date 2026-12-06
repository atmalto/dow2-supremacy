#include "gear_buttons_hook.h"

#include "code_patch.h"

// DOW2.exe, never relocated. Both are thiscall(screen, a2, a3) with retn 8; the body runs only when a3 is 0.
// Each starts with `mov eax, imm32` (5 bytes, stolen) and `call __EH_prolog` (relative, not stolen).
namespace {
unsigned char* const kReady = reinterpret_cast<unsigned char*>(0x4A4780);
unsigned char* const kBack = reinterpret_cast<unsigned char*>(0x4A4692);
const unsigned char kReadyCode[] = {0xB8, 0x37, 0x70, 0xEF, 0x00, 0xE8};
const unsigned char kBackCode[] = {0xB8, 0x71, 0xAE, 0xF1, 0x00, 0xE8};
constexpr int kStolen = 5;

using Handler = char(__thiscall*)(void* screen, int a2, int a3);
Handler stock_ready = nullptr;
Handler stock_back = nullptr;
GearButtonPressed pressed_callback = nullptr;

char __fastcall on_ready(void* screen, void*, int a2, int a3) {
  const char result = stock_ready(screen, a2, a3);
  if (a3 == 0) pressed_callback(GearButton::Ready);
  return result;
}

char __fastcall on_back(void* screen, void*, int a2, int a3) {
  const char result = stock_back(screen, a2, a3);
  if (a3 == 0) pressed_callback(GearButton::Back);
  return result;
}

const char* hook(unsigned char* handler, Handler* stock, const void* replacement) {
  *stock = reinterpret_cast<Handler>(make_trampoline(handler, kStolen));
  if (!*stock) return "no memory for the trampoline";
  if (!patch_code_with_jump(handler, kStolen, replacement)) return "cannot write the code";
  return nullptr;
}
}  // namespace

const char* install_gear_buttons_hook(GearButtonPressed pressed) {
  if (!has_code_bytes(kReady, kReadyCode, sizeof(kReadyCode))) return "unexpected bytes at 0x4A4780";
  if (!has_code_bytes(kBack, kBackCode, sizeof(kBackCode))) return "unexpected bytes at 0x4A4692";
  pressed_callback = pressed;
  const char* refusal = hook(kReady, &stock_ready, reinterpret_cast<const void*>(&on_ready));
  if (!refusal) refusal = hook(kBack, &stock_back, reinterpret_cast<const void*>(&on_back));
  return refusal;
}
