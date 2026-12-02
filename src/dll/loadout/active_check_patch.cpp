#include "active_check_patch.h"

#include "code_patch.h"

namespace {
unsigned char* const kCheck = reinterpret_cast<unsigned char*>(0x833079);
// cmp byte [eax+0Ch], 0; je 0x833200
const unsigned char kStock[] = {0x80, 0x78, 0x0C, 0x00, 0x0F, 0x84, 0x7D, 0x01, 0x00, 0x00};

unsigned char check_open = 0;

// eax holds the Last Stand manager, as in the replaced instructions.
__declspec(naked) void answer_if_active_or_filled() {
  __asm {
    cmp byte ptr [eax + 0Ch], 0
    jne answer
    cmp check_open, 0
    jne answer
    push 833200h        // stock: nothing to tell
    ret
  answer:
    push 833083h        // stock: the instruction after the check
    ret
  }
}
}  // namespace

bool has_expected_active_check() { return has_code_bytes(kCheck, kStock, sizeof(kStock)); }

bool patch_active_check() {
  return patch_code_with_jump(kCheck, sizeof(kStock), reinterpret_cast<const void*>(&answer_if_active_or_filled));
}

OpenActiveCheck::OpenActiveCheck() { check_open = 1; }

OpenActiveCheck::~OpenActiveCheck() { check_open = 0; }
