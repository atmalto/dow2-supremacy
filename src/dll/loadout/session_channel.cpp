#include "session_channel.h"

#include <windows.h>

#include <atomic>
#include <cstring>
#include <mutex>
#include <set>
#include <string>

#include "code_patch.h"
#include "dll_log.h"
#include "hero_values.h"
#include "mock_player.h"

namespace {
constexpr int kOwnKey = 0xE7;    // a channel key the game does not use
constexpr int kLobbyKey = 253;   // the game's own lobby messages
constexpr int kReliable = 3;
constexpr int kLargestMessage = 1200;

// Session::SendData: mode in ecx, the data pointer also in edx; peer 0 is everyone.
using SendData = int(__fastcall*)(int mode, const void* data_again, void* session, int peer, int key,
                                  const void* data, int length);
// The GameData-received constructor: ecx -> sender; payload is { data, capacity, length }.
using DataReceived = void*(__fastcall*)(void* sender, void* edx, void* event, void* payload, int key, int a, int b);

// Handles one peer message: stdcall with four arguments; ecx and edx are passed on untouched.
using ProcessMessage = char(__fastcall*)(void* ecx, void* edx, void* session, void* peer, void* message, void* count);

unsigned char* const kSendTarget = reinterpret_cast<unsigned char*>(0x61D3A0);
unsigned char* const kReceiveTarget = reinterpret_cast<unsigned char*>(0x619790);
unsigned char* const kProcessTarget = reinterpret_cast<unsigned char*>(0x621120);
const unsigned char kSendPrologue[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8};
const unsigned char kReceivePrologue[] = {0x64, 0xA1, 0x00, 0x00, 0x00, 0x00};
const unsigned char kProcessPrologue[] = {0x6A, 0xFF, 0x68, 0x0A, 0x0B, 0xF1, 0x00};
constexpr int kStolen = 6;
constexpr int kProcessStolen = 7;

SendData stock_send = nullptr;
DataReceived stock_received = nullptr;
ProcessMessage stock_process = nullptr;
ReceivedLoadouts store;
// Set by the receive hook while the message being processed on this thread is a lobby message.
thread_local bool lobby_message_taken = false;

void log_hero(const char* what, const HeroLoadoutRecord& hero) {
  write_log("%s: player %llx %s", what, static_cast<unsigned long long>(hero.player), hero.hero.c_str());
  for (int slot = 0; slot < static_cast<int>(hero.wargear.size()); ++slot) {
    const WargearRecord& item = hero.wargear[slot];
    if (!item.name.empty()) write_log("%s:   slot %d id %u %s", what, slot, item.id, item.name.c_str());
  }
}

std::atomic<void*> last_session{nullptr};

// What the others will hold of this player (R16). Logs it, as the store now holds it, when new or changed.
void keep_own_copy(const HeroLoadoutRecord& hero, std::uint64_t player) {
  HeroLoadoutRecord before, now;
  const bool had = store.find(player, hero.hero, before);
  if (!store.keep_sent(hero, player) || !store.find(player, hero.hero, now)) return;
  if (!had || encode_loadout(before) != encode_loadout(now)) log_hero("kept own", now);
}

void send_own_heroes(void* session, bool after_received) {
  // Every distinct message stays alive: the game may still hold the pointer after the call.
  static std::set<std::string> messages;
  static std::recursive_mutex sending_now;  // the game's threads and a resend from the menu
  const std::lock_guard<std::recursive_mutex> lock(sending_now);
  last_session = session;
  const std::uint64_t player = local_online_id();
  const std::vector<HeroLoadoutRecord> heroes = player ? read_own_heroes(player) : std::vector<HeroLoadoutRecord>();
  if (heroes.empty()) {
    static bool told = false;
    if (!told) write_log("send: nothing, %s", player ? "no hero records (open Last Stand hero selection)"
                                                     : "no local profile");
    told = true;
    return;
  }
  static bool named[2] = {};
  if (!named[after_received]) {
    write_log("send: first after %s lobby message, session %p", after_received ? "a received" : "an own", session);
    named[after_received] = true;
  }
  std::vector<HeroLoadoutRecord> sending = heroes;  // every hero (travel R2b)
  if (is_mock_player_test_on()) {
    const std::vector<HeroLoadoutRecord> mock = make_mock_heroes(heroes);
    sending.insert(sending.end(), mock.begin(), mock.end());
  }
  for (const HeroLoadoutRecord& hero : sending) {
    const std::string bytes = encode_loadout(hero);
    if (bytes.empty()) continue;
    keep_own_copy(hero, player);
    const auto inserted = messages.insert(bytes);
    const std::string& message = *inserted.first;
    stock_send(kReliable, message.data(), session, 0, kOwnKey, message.data(), static_cast<int>(message.size()));
    if (inserted.second) log_hero("send", hero);
  }
}

int __fastcall send_data(int mode, const void* data_again, void* session, int peer, int key, const void* data,
                         int length) {
  const int result = stock_send(mode, data_again, session, peer, key, data, length);
  if ((key & 0xFF) == kLobbyKey && !is_joiner_test_on()) send_own_heroes(session, false);
  return result;
}

char __fastcall process_message(void* ecx, void* edx, void* session, void* peer, void* message, void* count) {
  lobby_message_taken = false;
  const char result = stock_process(ecx, edx, session, peer, message, count);
  if (lobby_message_taken) {
    lobby_message_taken = false;
    send_own_heroes(session, true);
  }
  return result;
}

void take(const unsigned char* payload) {
  const void* const data = *reinterpret_cast<const void* const*>(payload);
  const int length = *reinterpret_cast<const int*>(payload + 8);
  HeroLoadoutRecord hero;
  if (length < 0 || length > kLargestMessage || !decode_loadout(data, length, hero)) {
    write_log("received: ignored a bad message of %d bytes", length);
    return;
  }
  HeroLoadoutRecord before;
  const bool had = store.find(hero.player, hero.hero, before);
  if (!store.keep(hero)) write_log("received: not kept, %s", hero.hero.c_str());
  else if (!had || encode_loadout(before) != encode_loadout(hero)) log_hero("received", hero);
}

void* __fastcall data_received(void* sender, void* edx, void* event, void* payload, int key, int a, int b) {
  void* const result = stock_received(sender, edx, event, payload, key, a, b);
  if ((key & 0xFF) == kOwnKey && payload) take(static_cast<const unsigned char*>(payload));
  if ((key & 0xFF) == kLobbyKey) lobby_message_taken = true;
  return result;
}
}  // namespace

const ReceivedLoadouts& received_loadouts() { return store; }

// The profile id of this computer's player, or 0.
std::uint64_t local_online_id() {
  void* const service = *reinterpret_cast<void**>(0x1335030);
  if (!service) return 0;
  using GetProfile = void*(__stdcall*)(void*);
  void* const profile = reinterpret_cast<GetProfile>((*static_cast<void***>(service))[10])(service);
  if (!profile) return 0;
  using Describe = char(__stdcall*)(void*, void*);
  unsigned char record[512] = {};
  if (!reinterpret_cast<Describe>((*static_cast<void***>(profile))[21])(profile, record)) return 0;
  std::uint64_t id = 0;
  std::memcpy(&id, record, sizeof(id));
  return id;
}

void resend_own_heroes() {
  if (void* const session = last_session) send_own_heroes(session, false);
}

const char* install_session_channel() {
  if (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) != 0x400000) return "the game is not at 0x400000";
  if (!has_code_bytes(kSendTarget, kSendPrologue, kStolen)) return "unexpected bytes at 0x61D3A0";
  if (!has_code_bytes(kReceiveTarget, kReceivePrologue, kStolen)) return "unexpected bytes at 0x619790";

  if (!has_code_bytes(kProcessTarget, kProcessPrologue, kProcessStolen)) return "unexpected bytes at 0x621120";

  stock_send = reinterpret_cast<SendData>(make_trampoline(kSendTarget, kStolen));
  stock_received = reinterpret_cast<DataReceived>(make_trampoline(kReceiveTarget, kStolen));
  stock_process = reinterpret_cast<ProcessMessage>(make_trampoline(kProcessTarget, kProcessStolen));
  if (!stock_send || !stock_received || !stock_process) return "no memory for the trampolines";

  // Receive first, so nothing is sent that could not be taken in.
  if (!patch_code_with_jump(kReceiveTarget, kStolen, reinterpret_cast<const void*>(&data_received)) ||
      !patch_code_with_jump(kProcessTarget, kProcessStolen, reinterpret_cast<const void*>(&process_message)) ||
      !patch_code_with_jump(kSendTarget, kStolen, reinterpret_cast<const void*>(&send_data))) {
    return "cannot write the code";
  }
  return nullptr;
}
