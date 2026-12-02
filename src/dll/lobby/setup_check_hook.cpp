#include "setup_check_hook.h"

#include "code_patch.h"
#include "gear_screen.h"

namespace {
// DOW2.exe, never relocated. The check stores its answer and keeps it until the setup changes again.
unsigned char* const kCheckSetup = reinterpret_cast<unsigned char*>(0x44618C);
const unsigned char kCheckSetupCode[] = {0xB8, 0x02, 0xE9, 0xF0, 0x00, 0xE8};
constexpr int kPatchedBytes = 5;  // its first instruction

using CheckSetup = char(__stdcall*)(int mode);
CheckSetup stock_check = nullptr;

char __stdcall on_check_setup(int mode) {
  const bool hidden = hide_activated_data();
  const char usable = stock_check(mode);
  if (hidden) restore_activated_data();
  return usable;
}
}  // namespace

const char* install_setup_check_hook() {
  if (!has_code_bytes(kCheckSetup, kCheckSetupCode, sizeof(kCheckSetupCode))) return "unexpected bytes at 0x44618C";
  stock_check = reinterpret_cast<CheckSetup>(make_trampoline(kCheckSetup, kPatchedBytes));
  if (!stock_check) return "no memory for the trampoline";
  if (!patch_code_with_jump(kCheckSetup, kPatchedBytes, reinterpret_cast<const void*>(&on_check_setup))) {
    return "cannot write the code";
  }
  return nullptr;
}
