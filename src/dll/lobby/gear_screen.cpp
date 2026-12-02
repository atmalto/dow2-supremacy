#include "gear_screen.h"

#include <cstdint>

#include "code_patch.h"

namespace {
constexpr uintptr_t kScreenRoot = 0x1335088;
constexpr uintptr_t kLastStandManager = 0x133567C;
constexpr uintptr_t kGearScreenId = 0x12BB6FC;
constexpr uintptr_t kFormsScreenId = 0x12BB7CC;
constexpr int kIdAt = 8, kVisibleAt = 0x1C, kShowSlot = 8, kRootPlacedAt = 0x44, kBackToHeroesAt = 11472;
constexpr int kActiveAt = 0x0C, kStateAt = 0x10, kLoadStateAt = 0x1C, kDataLoaded = 2;
const unsigned char kActivateCode[] = {0x51, 0x8B, 0x41, 0x1C, 0x83, 0xE8, 0x01};  // at 0x7A4840

using Activate = void(__fastcall*)(void* manager, void* callback);
using Fill = void*(__thiscall*)(void* screen, int hero_index);
using Place = void(__thiscall*)(void* screen);
const auto activate = reinterpret_cast<Activate>(0x7A4840);
const auto fill = reinterpret_cast<Fill>(0x4A4020);
const auto place = reinterpret_cast<Place>(0x682070);

bool activated_here = false;

template <typename Value>
Value& at(void* object, int offset) {
  return *reinterpret_cast<Value*>(static_cast<char*>(object) + offset);
}

void* manager() { return *reinterpret_cast<void**>(kLastStandManager); }

// The front end's screen with the id held at `id_address`, or nullptr.
void* find_screen(uintptr_t id_address) {
  const int id = *reinterpret_cast<const int*>(id_address);
  void* const root = *reinterpret_cast<void**>(kScreenRoot);
  if (!root || id < 0) return nullptr;
  for (void** group = at<void**>(root, 0); group < at<void**>(root, 4); ++group) {
    for (void** screen = at<void**>(*group, 4); screen < at<void**>(*group, 8); ++screen) {
      if (at<int>(*screen, kIdAt) == id) return *screen;
    }
  }
  return nullptr;
}

// The steps of the game's own show/hide (0x682730), which takes its arguments in registers.
void set_visible(void* screen, bool visible) {
  unsigned char& shown = at<unsigned char>(screen, kVisibleAt);
  if ((shown != 0) == visible) return;
  shown = visible ? 1 : 0;
  if (visible) {
    place(screen);
    at<unsigned char>(*reinterpret_cast<void**>(kScreenRoot), kRootPlacedAt) = 1;
  }
  using Changed = void(__thiscall*)(void*);
  reinterpret_cast<Changed>((*static_cast<void***>(screen))[kShowSlot])(screen);
}
}  // namespace

const char* check_gear_screen_code() {
  const unsigned char fill_code[] = {0xB8, 0xBF, 0x00, 0xED, 0x00, 0xE8};
  const unsigned char place_code[] = {0x6A, 0xFF, 0x68, 0x20, 0x60, 0xEC, 0x00};
  if (!has_code_bytes(reinterpret_cast<unsigned char*>(0x7A4840), kActivateCode, sizeof(kActivateCode))) {
    return "unexpected bytes at 0x7A4840";
  }
  if (!has_code_bytes(reinterpret_cast<unsigned char*>(0x4A4020), fill_code, sizeof(fill_code))) {
    return "unexpected bytes at 0x4A4020";
  }
  if (!has_code_bytes(reinterpret_cast<unsigned char*>(0x682070), place_code, sizeof(place_code))) {
    return "unexpected bytes at 0x682070";
  }
  return nullptr;
}

bool is_last_stand_data_loaded() {
  void* const state = manager();
  return state && (at<unsigned char>(state, kActiveAt) || at<int>(state, kLoadStateAt) == kDataLoaded);
}

bool activate_last_stand_data() {
  void* const state = manager();
  if (!state) return false;
  if (at<unsigned char>(state, kActiveAt)) return true;
  if (at<int>(state, kLoadStateAt) != kDataLoaded) return false;
  void* no_callback[2] = {};
  activate(state, no_callback);
  activated_here = at<unsigned char>(state, kActiveAt) != 0;
  return activated_here;
}

void release_last_stand_data() {
  if (activated_here && manager()) at<unsigned char>(manager(), kActiveAt) = 0;
  activated_here = false;
}

bool needs_hero_records() {
  void* const state = manager();
  return state && !at<void*>(state, kStateAt) && !at<unsigned char>(state, kActiveAt) &&
         at<int>(state, kLoadStateAt) == kDataLoaded;
}

bool load_hero_records() {
  static const bool expected =
      has_code_bytes(reinterpret_cast<unsigned char*>(0x7A4840), kActivateCode, sizeof(kActivateCode));
  if (!expected || !needs_hero_records()) return false;
  void* const state = manager();
  void* no_callback[2] = {};
  activate(state, no_callback);
  at<unsigned char>(state, kActiveAt) = 0;
  return at<void*>(state, kStateAt) != nullptr;
}

bool hide_activated_data() {
  if (!activated_here || !manager() || !at<unsigned char>(manager(), kActiveAt)) return false;
  at<unsigned char>(manager(), kActiveAt) = 0;
  return true;
}

void restore_activated_data() {
  if (manager()) at<unsigned char>(manager(), kActiveAt) = 1;
}

bool show_gear_screen(int hero_index) {
  void* const gear = find_screen(kGearScreenId);
  void* const forms = find_screen(kFormsScreenId);
  if (!gear || !forms) return false;
  at<unsigned char>(gear, kBackToHeroesAt) = 0;  // "Back" returns to what is underneath
  fill(gear, hero_index);
  set_visible(forms, false);
  set_visible(gear, true);
  return true;
}

bool is_gear_screen_visible() {
  void* const gear = find_screen(kGearScreenId);
  return gear && at<unsigned char>(gear, kVisibleAt) != 0;
}

void hide_gear_screen() {
  void* const gear = find_screen(kGearScreenId);
  void* const forms = find_screen(kFormsScreenId);
  if (gear) set_visible(gear, false);
  if (forms) set_visible(forms, true);
}
