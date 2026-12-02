#include "picker_open_hook.h"

#include "code_patch.h"

// Addresses and conventions: specs/ui/lobby-gear/data-model.md.
namespace {
// In the picker's fill, the picker in esi: push entry (+80), push army (+76).
unsigned char* const kSend = reinterpret_cast<unsigned char*>(0x488942);
const unsigned char kSendCode[] = {0xFF, 0x76, 0x50, 0xFF, 0x76, 0x4C};
constexpr int kArmyAt = 76, kEntryAt = 80, kSlotAt = 84;

void* after_send = reinterpret_cast<void*>(0x488948);
ChooseOnOpen choose_on_open = nullptr;
int sent_entry = 0;

int read_at(const char* picker, int offset) { return *reinterpret_cast<const int*>(picker + offset); }

void __cdecl take_entry(const char* picker) {
  sent_entry = choose_on_open({read_at(picker, kArmyAt), read_at(picker, kEntryAt), read_at(picker, kSlotAt)});
}

// The two pushes are done here, with the chosen entry; the picker's own entry stays what its screen shows.
__declspec(naked) void on_send() {
  __asm {
    pushfd
    pushad
    push esi
    call take_entry
    add esp, 4
    popad
    popfd
    push sent_entry
    push dword ptr [esi + 4Ch]
    jmp after_send
  }
}
}  // namespace

const char* install_picker_open_hook(ChooseOnOpen choose) {
  if (!has_code_bytes(kSend, kSendCode, sizeof(kSendCode))) return "unexpected bytes at 0x488942";
  choose_on_open = choose;
  if (!patch_code_with_jump(kSend, sizeof(kSendCode), reinterpret_cast<const void*>(&on_send))) {
    return "cannot write the code";
  }
  return nullptr;
}
