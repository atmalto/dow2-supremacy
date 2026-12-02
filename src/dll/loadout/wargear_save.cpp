#include "wargear_save.h"

#include <cstdint>

#include "code_patch.h"
#include "dll_log.h"
#include "save_rule.h"

namespace {
constexpr uintptr_t kLastStandManager = 0x133567C;
constexpr int kActiveAt = 0x0C, kStateAt = 0x10, kLoadFlagsAt = 0x40;
// The writer leaves here when no hero has experience or prestige: mov ecx, [esp+13Ch], then the epilogue.
unsigned char* const kNothingToWrite = reinterpret_cast<unsigned char*>(0x7A4FE4);
const unsigned char kNothingToWriteCode[] = {0x8B, 0x8C, 0x24, 0x3C, 0x01, 0x00, 0x00};
// The loader's validator: mov eax, [edx+2E4h] (best wave); cmp eax, 1; jl reject. The 1 is the third byte of the cmp.
unsigned char* const kWaveCheck = reinterpret_cast<unsigned char*>(0x7DDA8F);
const unsigned char kWaveCheckCode[] = {0x8B, 0x82, 0xE4, 0x02, 0x00, 0x00, 0x83, 0xF8, 0x01, 0x0F, 0x8C};
constexpr int kLowestWaveAt = 8;
// The follow-up of a loaded hero record: mov ecx, [eax+8]; sub ecx, [eax+4]. The loader reads a hero the game does not
// have into a blank record, to skip it; eax is then null and the stock game crashes here (R9).
unsigned char* const kHeroList = reinterpret_cast<unsigned char*>(0x7E1152);
const unsigned char kHeroListCode[] = {0x8B, 0x48, 0x08, 0x2B, 0x48, 0x04};

using Write = void(__thiscall*)(void* manager);
const auto write_save = reinterpret_cast<Write>(0x7A4F80);

void* write_part = reinterpret_cast<void*>(0x7A4FF9);  // where the writer goes when there is something to write
void* leave_part = reinterpret_cast<void*>(0x7A4FEB);  // behind the replaced instruction
bool forcing = false;
bool installed = false;

// Stock behaviour, except during our own call (R4).
__declspec(naked) void on_nothing_to_write() {
  __asm {
    cmp forcing, 0
    jne write
    mov ecx, [esp + 13Ch]
    jmp leave_part
  write:
    jmp write_part
  }
}

void* hero_list_part = reinterpret_cast<void*>(0x7E1158);  // behind the replaced instructions
unsigned char empty_list[16] = {};                          // begin and end both null: nothing to walk

// A blank record gets the empty list; every other record is read as stock (R9).
__declspec(naked) void on_hero_list() {
  __asm {
    test eax, eax
    jnz have_list
    mov eax, offset empty_list
  have_list:
    mov ecx, [eax + 8]
    sub ecx, [eax + 4]
    jmp hero_list_part
  }
}

template <typename Value>
Value read(const void* object, int offset) {
  return *reinterpret_cast<const Value*>(static_cast<const char*>(object) + offset);
}
}  // namespace

const char* install_wargear_save() {
  if (!has_code_bytes(kNothingToWrite, kNothingToWriteCode, sizeof(kNothingToWriteCode))) {
    return "unexpected bytes at 0x7A4FE4";
  }
  if (!has_code_bytes(kWaveCheck, kWaveCheckCode, sizeof(kWaveCheckCode))) return "unexpected bytes at 0x7DDA8F";
  if (!has_code_bytes(kHeroList, kHeroListCode, sizeof(kHeroListCode))) return "unexpected bytes at 0x7E1152";
  // The loader first (R3a, R9): a save the game cannot read back must never be written.
  if (!patch_code_with_jump(kHeroList, sizeof(kHeroListCode), reinterpret_cast<const void*>(&on_hero_list))) {
    return "cannot write the hero record reader's code";
  }
  if (!patch_code_byte(kWaveCheck + kLowestWaveAt, 0)) return "cannot write the save loader's code";
  if (!patch_code_with_jump(kNothingToWrite, sizeof(kNothingToWriteCode),
                            reinterpret_cast<const void*>(&on_nothing_to_write))) {
    return "cannot write the save writer's code";
  }
  installed = true;
  return nullptr;
}

void save_wargear() {
  if (!installed) return;
  void* const manager = *reinterpret_cast<void**>(kLastStandManager);
  if (!manager || !read<void*>(manager, kStateAt)) {
    write_log("wargear save: skipped, no Last Stand data");
    return;
  }
  const bool active = read<unsigned char>(manager, kActiveAt) != 0;
  const int flags = read<int>(manager, kLoadFlagsAt);
  if (!may_force_save(active, flags)) {
    write_log("wargear save: skipped, active %d load flags %d", active, flags);
    return;
  }
  forcing = true;
  write_save(manager);
  forcing = false;
  write_log("wargear save: the game's writer ran");
}
