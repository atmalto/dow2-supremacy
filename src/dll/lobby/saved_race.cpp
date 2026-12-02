#include "saved_race.h"

#include "army_rule.h"
#include "code_patch.h"
#include "dll_log.h"
#include "skirmish_roster.h"

namespace {
// DOW2.exe, never relocated. Inside the saved-army reader 0x46354D, right after it has the number in [ebp-4].
unsigned char* const kRead = reinterpret_cast<unsigned char*>(0x4635A9);
const unsigned char kReadCode[] = {0x83, 0x7D, 0xFC, 0xFF, 0x8B, 0xF0};
void* read_part = reinterpret_cast<void*>(0x4635AF);
// The race numbers the game keeps for its races named "eldar", "tau" and "necron".
const int* const kEldar = reinterpret_cast<const int*>(0x12BBFC4);
const int* const kTau = reinterpret_cast<const int*>(0x12BBFDC);
const int* const kNecron = reinterpret_cast<const int*>(0x12BBFE0);

void __cdecl replace_unoffered_army(int* saved) {
  const int army = army_for_saved(*saved, {read_race_ids(), *kTau, *kNecron, *kEldar});
  if (army == *saved) return;
  write_log("saved race: %d is not offered here, using %d", *saved, army);
  *saved = army;
}

__declspec(naked) void on_read() {
  __asm {
    pushad
    lea eax, [ebp - 4]
    push eax
    call replace_unoffered_army
    add esp, 4
    popad
    cmp dword ptr [ebp - 4], -1
    mov esi, eax
    jmp read_part
  }
}
}  // namespace

const char* install_saved_race() {
  if (!has_code_bytes(kRead, kReadCode, sizeof(kReadCode))) return "unexpected bytes at 0x4635A9";
  if (!patch_code_with_jump(kRead, sizeof(kReadCode), reinterpret_cast<const void*>(&on_read))) {
    return "cannot write the saved army reader's code";
  }
  return nullptr;
}
