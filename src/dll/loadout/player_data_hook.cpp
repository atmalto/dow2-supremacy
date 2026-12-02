#include "player_data_hook.h"

#include <windows.h>

#include "active_check_patch.h"
#include "code_patch.h"
#include "dll_log.h"
#include "gear_screen.h"
#include "hero_map_file.h"
#include "hero_values.h"
#include "seat_choice.h"
#include "session_channel.h"

namespace {
// __stdcall(out, Player*).
using GetPlayerData = void*(__stdcall*)(void* out, void* player);

unsigned char* const kTarget = reinterpret_cast<unsigned char*>(0x833060);
// push esi; call ds:[GetContext]. Both run unchanged from the trampoline.
const unsigned char kPrologue[] = {0x56, 0xFF, 0x15, 0xF0, 0x75, 0xF8, 0x00};
constexpr int kStolen = sizeof(kPrologue);

GetPlayerData stock = nullptr;

int id_of(void* player) {
  using PlayerId = int(__thiscall*)(void*);
  return reinterpret_cast<PlayerId>((*static_cast<void***>(player))[2])(player);
}

void* __stdcall answer_player_data(void* out, void* player) {
  if (!player) return stock(out, player);
  const int id = id_of(player);
  const AiSeatTest ai_test = is_mock_player_test_on() ? AiSeatTest::MockPlayer
                             : is_loopback_test_on()  ? AiSeatTest::Loopback
                                                      : AiSeatTest::Off;
  release_last_stand_data();  // a gear screen still up must not leave this computer's seats unfilled (travel R13)
  const SeatChoice choice = choose_seat(is_last_stand_active(), read_match_players(), received_loadouts(), id, ai_test,
                                        hero_map_beside_game());
  if (choice.refusal) {
    write_log("player %d: not filled, %s", id, choice.refusal);
    return stock(out, player);
  }
  const FilledSeat filled(choice.seat, choice.loadout);
  if (filled.refusal()) {
    write_log("player %d: seat %d not filled, %s", id, choice.seat, filled.refusal());
    return stock(out, player);
  }
  write_log("player %d: seat %d filled with %s received from player %llx", id, choice.seat,
            choice.loadout.hero.c_str(), static_cast<unsigned long long>(choice.loadout.player));
  for (const WargearRecord& item : choice.loadout.wargear) {
    if (!item.name.empty()) write_log("player %d:   %s", id, item.name.c_str());
  }
  const OpenActiveCheck open;
  return stock(out, player);
}
}  // namespace

const char* install_player_data_hook() {
  if (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) != 0x400000) return "the game is not at 0x400000";
  if (!has_code_bytes(kTarget, kPrologue, kStolen)) return "unexpected bytes at 0x833060";
  if (!has_expected_active_check()) return "unexpected bytes at 0x833079";

  stock = reinterpret_cast<GetPlayerData>(make_trampoline(kTarget, kStolen));
  if (!stock) return "no memory for the trampoline";

  // The check first: alone it changes nothing, as no seat is ever filled without the entry hook.
  if (!patch_active_check()) return "cannot write the code";
  if (!patch_code_with_jump(kTarget, kStolen, reinterpret_cast<const void*>(&answer_player_data))) {
    return "cannot write the code";
  }
  return nullptr;
}
