#include "gear_model.h"

#include "code_patch.h"

// Addresses and conventions: specs/ui/lobby-gear/data-model.md.
namespace {
unsigned char* const kLoad = reinterpret_cast<unsigned char*>(0x4A4FB0);
const unsigned char kLoadCode[] = {0xB8, 0xA9, 0x24, 0xF1, 0x00, 0xE8};
constexpr int kViewAt = 0x2B90, kRecordAt = 0x2B98, kModelsBeginAt = 292, kModelsEndAt = 296;

using LoadHeroModel = void(__thiscall*)(void* screen, int pose_group);
}  // namespace

const char* check_gear_model_code() {
  return has_code_bytes(kLoad, kLoadCode, sizeof(kLoadCode)) ? nullptr : "unexpected bytes at 0x4A4FB0";
}

bool load_gear_model(void* view, int record) {
  // The loader reads only these two fields of the gear screen, so a screen holding just them serves.
  static char screen[kRecordAt + sizeof(int)] = {};
  *reinterpret_cast<void**>(screen + kViewAt) = view;
  *reinterpret_cast<int*>(screen + kRecordAt) = record;
  reinterpret_cast<LoadHeroModel>(kLoad)(screen, 0);
  const char* const models = static_cast<const char*>(view);
  return *reinterpret_cast<const void* const*>(models + kModelsBeginAt) !=
         *reinterpret_cast<const void* const*>(models + kModelsEndAt);
}
