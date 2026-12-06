#include "picker_view_hook.h"

#include <string>

#include "code_patch.h"
#include "dll_log.h"

// Addresses and conventions: specs/ui/lobby-gear/data-model.md.
namespace {
constexpr int kImageAt = 0x78;
constexpr int kViewAt = 0x7C;
constexpr int kSlotAt = 84;
constexpr int kStolen = 7;
unsigned char* const kFill = reinterpret_cast<unsigned char*>(0x488868);
const unsigned char kFillPrologue[] = {0x51, 0x56, 0x57, 0x6A, 0x00, 0x8B, 0xF0};
unsigned char* const kBuild = reinterpret_cast<unsigned char*>(0x489263);
const unsigned char kBuildPrologue[] = {0xB8, 0x4F, 0xDE, 0xF0, 0x00};
// thiscall that ignores `this` and takes the picker.
using BuildView = void(__stdcall*)(void* picker);
// The picker's OnSelectHero: thiscall(picker, entry as text).
constexpr int kEntryAt = 80;
constexpr unsigned long kSelectHero = 0x4889C2;
using SelectHero = void(__thiscall*)(void* picker, const char* entry);
// The clan or chapter colour object the picker keeps, and the game's two calls that put it on a view.
constexpr int kColoursAt = 176;
constexpr unsigned long kCopyColours = 0x4A8FB2;  // view in eax, the object on the stack
constexpr unsigned long kColourStep = 0x4A83F3;   // fastcall(0, 0, view)

void* stock_fill = nullptr;

// The release hid the picture the view is drawn into: SetVisible takes the sprite in ecx and the flag in al.
void show_sprite(void* sprite) {
  const unsigned long set_visible = 0x685450;
  __asm {
    mov ecx, sprite
    mov al, 1
    call set_visible
  }
}

const char* filled_picker = nullptr;

void __cdecl restore_view(char* picker) {
  filled_picker = picker;
  if (!picker || *reinterpret_cast<void**>(picker + kViewAt)) return;
  reinterpret_cast<BuildView>(kBuild)(picker);
  show_sprite(*reinterpret_cast<void**>(picker + kImageAt));
  write_log("lobby gear: rebuilt the hero view of 'Select Hero'");
}

// The picker comes in eax.
__declspec(naked) void on_fill() {
  __asm {
    pushfd
    pushad
    push eax
    call restore_view
    add esp, 4
    popad
    popfd
    jmp stock_fill
  }
}
}  // namespace

void show_picker_again() {
  char* picker = const_cast<char*>(filled_picker);
  if (!picker) return;
  restore_view(picker);
  // The game's own pick of the hero the picker holds: it loads the model into the new view.
  const std::string entry = std::to_string(*reinterpret_cast<const int*>(picker + kEntryAt));
  reinterpret_cast<SelectHero>(kSelectHero)(picker, entry.c_str());
  // The colours, as the end of the game's clan/chapter change (0x489393) applies them. Both calls may leave their
  // arguments on the stack, so the stack pointer is put back.
  void* const view = *reinterpret_cast<void**>(picker + kViewAt);
  char* const colours = picker + kColoursAt;
  const unsigned long copy_colours = kCopyColours, colour_step = kColourStep;
  __asm {
    mov esi, esp
    push colours
    mov eax, view
    call copy_colours
    mov esp, esi
    push view
    xor ecx, ecx
    xor edx, edx
    call colour_step
    mov esp, esi
  }
  write_log("lobby gear: 'Select Hero' shown again with entry %s", entry.c_str());
}

int picker_slot() { return filled_picker ? *reinterpret_cast<const int*>(filled_picker + kSlotAt) : -1; }

const char* install_picker_view_hook() {
  if (!has_code_bytes(kFill, kFillPrologue, kStolen)) return "unexpected bytes at 0x488868";
  if (!has_code_bytes(kBuild, kBuildPrologue, sizeof(kBuildPrologue))) return "unexpected bytes at 0x489263";
  stock_fill = make_trampoline(kFill, kStolen);
  if (!stock_fill) return "no memory for the trampoline";
  if (!patch_code_with_jump(kFill, kStolen, reinterpret_cast<const void*>(&on_fill))) return "cannot write the code";
  return nullptr;
}
