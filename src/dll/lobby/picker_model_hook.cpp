#include "picker_model_hook.h"

#include <cstring>

#include "code_patch.h"

// Addresses and conventions: specs/ui/lobby-gear/data-model.md.
namespace {
// The picker's fill, hero click and race change; each is `call 0x464209`.
constexpr uintptr_t kCallSites[] = {0x4888F7, 0x488AB9, 0x4893DB};
constexpr uintptr_t kSetModel = 0x464209;

using SetPickerModel = void*(__stdcall*)(void* view, int army, int entry, int level, const wchar_t* chapter);

ShowPickerModel show_other_model = nullptr;

// The game passes army and entry as bytes in whole stack slots.
void* __stdcall on_set_model(void* view, int army, int entry, int level, const wchar_t* chapter) {
  if (view && show_other_model(view, army & 0xFF, entry & 0xFF)) return nullptr;
  return reinterpret_cast<SetPickerModel>(kSetModel)(view, army, entry, level, chapter);
}

int call_distance(uintptr_t site, uintptr_t target) { return static_cast<int>(target - (site + 5)); }

bool is_expected_call(uintptr_t site) {
  const int distance = call_distance(site, kSetModel);
  unsigned char expected[5] = {0xE8};
  std::memcpy(expected + 1, &distance, 4);
  return has_code_bytes(reinterpret_cast<unsigned char*>(site), expected, sizeof(expected));
}
}  // namespace

const char* install_picker_model_hook(ShowPickerModel show) {
  for (const uintptr_t site : kCallSites) {
    if (!is_expected_call(site)) return "unexpected bytes at a call of 0x464209";
  }
  show_other_model = show;
  for (const uintptr_t site : kCallSites) {
    if (!patch_call_target(reinterpret_cast<unsigned char*>(site), reinterpret_cast<const void*>(&on_set_model))) {
      return "cannot write the code";
    }
  }
  return nullptr;
}
