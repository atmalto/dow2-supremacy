#include "picker_accept_hook.h"

#include "code_patch.h"
#include "gear_screen.h"

namespace {
// DOW2.exe: the hero select panel's accept, and what it keeps.
unsigned char* const kAccept = reinterpret_cast<unsigned char*>(0x488AED);
const unsigned char kAcceptPrologue[] = {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x18};
constexpr int kArmyAt = 76, kEntryAt = 80, kSlotAt = 84, kModeAt = 100, kTakesAcceptAt = 130;

using Accept = void(__thiscall*)(void* picker, int argument);
Accept stock_accept = nullptr;
ChooseEntry choose_entry = nullptr;
OpenGear open_gear = nullptr;

HeldPick held;
void* held_picker = nullptr;
int held_argument = 0;

template <typename Value>
Value& at(void* object, int offset) {
  return *reinterpret_cast<Value*>(static_cast<char*>(object) + offset);
}

// The clan or chapter the game stores for a race when the picker's accept runs (R51); the gear screen reads it there.
constexpr int kDropdownAt = 132, kNotStored = -1;
constexpr unsigned long kColourManagerAt = 0x1335690;  // holds the pointer to the manager
constexpr unsigned long kReadChapter = 0x8058B0;       // stdcall(manager, race): -1 when none is stored
constexpr unsigned long kStoreChapter = 0x805920;      // stdcall(manager, race, chapter)
constexpr unsigned long kChosenChapter = 0x493FE2;     // edi = the picker's dropdown list, eax = the chosen chapter

int colour_manager() { return *reinterpret_cast<int*>(kColourManagerAt); }

int read_stored_chapter(int race) {
  const int manager = colour_manager();
  int chapter = kNotStored;
  __asm {
    push race
    push manager
    call kReadChapter
    mov chapter, eax
  }
  return chapter;
}

int read_chosen_chapter(void* picker) {
  void* dropdown = static_cast<char*>(picker) + kDropdownAt;
  int chapter = kNotStored;
  __asm {
    push edi
    mov edi, dropdown
    call kChosenChapter
    pop edi
    mov chapter, eax
  }
  return chapter;
}

void store_chapter(int race, int chapter) {
  const int manager = colour_manager();
  __asm {
    push chapter
    push race
    push manager
    call kStoreChapter
  }
}

struct StoredChapter {
  bool replaced = false;
  int race = 0;
  int before = kNotStored;
};
StoredChapter replaced_chapter;

// A pick for the lobby (mode byte 0) stores the chosen chapter; done now, the gear screen wears it (R51).
void store_chosen_chapter_for_gear(void* picker) {
  replaced_chapter = StoredChapter();
  if (at<unsigned char>(picker, kModeAt) != 0) return;
  const int race = at<int>(picker, kArmyAt);
  replaced_chapter.before = read_stored_chapter(race);
  replaced_chapter.race = race;
  replaced_chapter.replaced = true;
  store_chapter(race, read_chosen_chapter(picker));
}

void put_back_stored_chapter() {
  if (replaced_chapter.replaced && replaced_chapter.before != kNotStored) {
    store_chapter(replaced_chapter.race, replaced_chapter.before);
  }
  replaced_chapter = StoredChapter();
}

// The game takes the "Ready" without the DLL's Last Stand data, as it always did.
void run_accept(void* picker, int argument, int entry) {
  at<int>(picker, kEntryAt) = entry;
  const bool hidden = hide_activated_data();
  stock_accept(picker, argument);
  if (hidden) restore_activated_data();
}

void __fastcall on_accept(void* picker, void*, int argument) {
  const bool takes = at<unsigned char>(picker, kTakesAcceptAt) != 0;  // else the game does nothing either
  if (!takes) {
    stock_accept(picker, argument);
    return;
  }
  const PickerPickRecord pick = {at<int>(picker, kArmyAt), at<int>(picker, kEntryAt), at<int>(picker, kSlotAt)};
  const int entry = choose_entry(pick);
  store_chosen_chapter_for_gear(picker);
  if (open_gear()) {  // the picker stays as it is until the gear screen's button decides (R47)
    held.hold(entry);
    held_picker = picker;
    held_argument = argument;
    return;
  }
  replaced_chapter = StoredChapter();  // the accept stores it as always
  run_accept(picker, argument, entry);
}
}  // namespace

const char* install_picker_accept_hook(ChooseEntry choose, OpenGear gear) {
  if (!has_code_bytes(kAccept, kAcceptPrologue, sizeof(kAcceptPrologue))) return "unexpected bytes at 0x488AED";
  stock_accept = reinterpret_cast<Accept>(make_trampoline(kAccept, sizeof(kAcceptPrologue)));
  if (!stock_accept) return "no memory for the trampoline";
  choose_entry = choose;
  open_gear = gear;
  if (!patch_code_with_jump(kAccept, sizeof(kAcceptPrologue), reinterpret_cast<const void*>(&on_accept))) {
    return "cannot write the code";
  }
  return nullptr;
}

HeldOutcome press_held_accept(GearButton button) {
  const int entry = held.entry();
  const HeldOutcome outcome = held.press(button);
  if (outcome == HeldOutcome::RunAccept) {
    replaced_chapter = StoredChapter();  // the accept stores it as always
    run_accept(held_picker, held_argument, entry);
  } else if (outcome == HeldOutcome::DropAccept) {
    put_back_stored_chapter();
  }
  return outcome;
}

HeldOutcome lose_held_accept() {
  const HeldOutcome outcome = held.lose();
  if (outcome == HeldOutcome::DropAccept) put_back_stored_chapter();
  return outcome;
}

bool is_accept_held() { return held.is_held(); }
