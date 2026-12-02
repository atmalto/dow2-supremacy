#include "picker_accept_hook.h"

#include "code_patch.h"

namespace {
// DOW2.exe: the hero select panel's accept, and what it keeps.
unsigned char* const kAccept = reinterpret_cast<unsigned char*>(0x488AED);
const unsigned char kAcceptPrologue[] = {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x18};
constexpr int kArmyAt = 76, kEntryAt = 80, kSlotAt = 84, kTakesAcceptAt = 130;

using Accept = void(__thiscall*)(void* picker, int argument);
Accept stock_accept = nullptr;
ChooseEntry choose_entry = nullptr;
AfterAccept after_accept = nullptr;

template <typename Value>
Value& at(void* object, int offset) {
  return *reinterpret_cast<Value*>(static_cast<char*>(object) + offset);
}

void __fastcall on_accept(void* picker, void*, int argument) {
  const bool takes = at<unsigned char>(picker, kTakesAcceptAt) != 0;  // else the game does nothing either
  if (takes) {
    const PickerPickRecord pick = {at<int>(picker, kArmyAt), at<int>(picker, kEntryAt), at<int>(picker, kSlotAt)};
    at<int>(picker, kEntryAt) = choose_entry(pick);
  }
  stock_accept(picker, argument);
  if (takes) after_accept();
}
}  // namespace

const char* install_picker_accept_hook(ChooseEntry choose, AfterAccept accepted) {
  if (!has_code_bytes(kAccept, kAcceptPrologue, sizeof(kAcceptPrologue))) return "unexpected bytes at 0x488AED";
  stock_accept = reinterpret_cast<Accept>(make_trampoline(kAccept, sizeof(kAcceptPrologue)));
  if (!stock_accept) return "no memory for the trampoline";
  choose_entry = choose;
  after_accept = accepted;
  if (!patch_code_with_jump(kAccept, sizeof(kAcceptPrologue), reinterpret_cast<const void*>(&on_accept))) {
    return "cannot write the code";
  }
  return nullptr;
}
