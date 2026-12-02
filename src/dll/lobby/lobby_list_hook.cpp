#include "lobby_list_hook.h"

#include "code_patch.h"
#include "gear_screen.h"

namespace {
// DOW2.exe, never relocated.
unsigned char* const kDrawPlayerList = reinterpret_cast<unsigned char*>(0x4911C4);
const unsigned char kDrawPlayerListCode[] = {0xB8, 0xDB, 0x27, 0xF1, 0x00};
constexpr int kPatchedBytes = 5;  // its first instruction

using DrawPlayerList = int(__stdcall*)(int panel);
DrawPlayerList stock_draw = nullptr;

int __stdcall on_draw_player_list(int panel) {
  const bool hidden = hide_activated_data();
  const int result = stock_draw(panel);
  if (hidden) restore_activated_data();
  return result;
}
}  // namespace

const char* install_lobby_list_hook() {
  if (!has_code_bytes(kDrawPlayerList, kDrawPlayerListCode, sizeof(kDrawPlayerListCode))) {
    return "unexpected bytes at 0x4911C4";
  }
  stock_draw = reinterpret_cast<DrawPlayerList>(make_trampoline(kDrawPlayerList, kPatchedBytes));
  if (!stock_draw) return "no memory for the trampoline";
  if (!patch_code_with_jump(kDrawPlayerList, kPatchedBytes, reinterpret_cast<const void*>(&on_draw_player_list))) {
    return "cannot write the code";
  }
  return nullptr;
}
