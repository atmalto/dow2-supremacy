#include "lobby_slots.h"

#include <windows.h>

#include <cstddef>

#include "code_patch.h"

namespace {
constexpr uintptr_t kSetupService = 0x1335014;
constexpr int kSessionSlot = 36 / 4, kReadSetupSlot = 4 / 4;
constexpr int kSlotsAt = 0x70, kCountAt = 0x78, kSlotBytes = 0xC8, kIdAt = 8, kHeroAt = 108;
constexpr std::size_t kSetupBytes = 0x200;  // more than the game's record takes
constexpr int kMostSlots = 16;

const unsigned char kMakeCode[] = {0xB8, 0x4C, 0x89, 0xF0, 0x00, 0xE8, 0x9D, 0x97, 0x9A, 0x00, 0x57, 0x8B, 0x7D, 0x08};
const unsigned char kFreeCode[] = {0xB8, 0x4C, 0x89, 0xF0, 0x00, 0xE8, 0x36, 0x97, 0x9A, 0x00, 0x56, 0x8B, 0x75, 0x08};

using SetupRecordCall = void*(__stdcall*)(void* record);
using GetSession = void*(__thiscall*)(void* service);
using ReadSetup = bool(__stdcall*)(void* session, void* record);
const auto make_record = reinterpret_cast<SetupRecordCall>(0x40172D);
const auto free_record = reinterpret_cast<SetupRecordCall>(0x401794);

void** methods(void* object) { return *static_cast<void***>(object); }
}  // namespace

std::vector<LobbySlotRecord> read_lobby_slots() {
  static const bool expected =
      has_code_bytes(reinterpret_cast<unsigned char*>(0x40172D), kMakeCode, sizeof(kMakeCode)) &&
      has_code_bytes(reinterpret_cast<unsigned char*>(0x401794), kFreeCode, sizeof(kFreeCode));
  std::vector<LobbySlotRecord> slots;
  void* const service = *reinterpret_cast<void**>(kSetupService);
  if (!expected || !service) return slots;
  void* const session = reinterpret_cast<GetSession>(methods(service)[kSessionSlot])(service);
  if (!session) return slots;

  alignas(8) unsigned char record[kSetupBytes] = {};
  make_record(record);
  if (reinterpret_cast<ReadSetup>(methods(session)[kReadSetupSlot])(session, record)) {
    const unsigned char* const first = *reinterpret_cast<unsigned char**>(record + kSlotsAt);
    const int count = *reinterpret_cast<const int*>(record + kCountAt);
    for (int at = 0; first && at < count && at < kMostSlots; ++at) {
      const unsigned char* const entry = first + kSlotBytes * at;
      slots.push_back({*reinterpret_cast<const std::uint64_t*>(entry + kIdAt),
                       *reinterpret_cast<const int*>(entry + kHeroAt)});
    }
  }
  free_record(record);
  return slots;
}
