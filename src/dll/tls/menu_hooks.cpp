#include "menu_hooks.h"

#include <windows.h>

#include <atomic>
#include <string>
#include <vector>

#include "code_patch.h"
#include "dll_log.h"
#include "gear_screen.h"
#include "lobby_gear_run.h"
#include "skirmish_roster.h"
#include "tls_flow.h"

namespace {
// The front end's FSCommand handler, and the function the game runs every frame.
using Dispatch = void(__thiscall*)(void* self, void* movie, const char* name, const char* argument);
unsigned char* const kCommand = reinterpret_cast<unsigned char*>(0x681AB0);
const unsigned char kCommandPrologue[] = {0x51, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x14};
unsigned char* const kFrame = reinterpret_cast<unsigned char*>(0x40E25E);
const unsigned char kFramePrologue[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8};

struct Handler {
  void* self;
  void* movie;
};

Dispatch stock_command = nullptr;
void* stock_frame = nullptr;
std::vector<Handler> handlers;  // each movie has its own, so a callback goes to all of them
TlsFlow flow;
// The buttons draw and take clicks on other threads than the menu's, so they only see these.
std::atomic<bool> lobby_open{false};
std::atomic<bool> gear_open{false};
std::atomic<bool> covered{false};
std::atomic<Destination> heading{Destination::SkirmishLobby};
std::atomic<float> done{0.0f};
std::atomic<Notice> notice{Notice::None};
std::atomic<bool> notice_close_requested{false};
std::atomic<bool> ready_blocked{false};
std::atomic<bool> ready_clicked{false};
std::atomic<bool> configure_requested{false};
std::atomic<bool> skirmish_requested{false};

void publish_screens() {
  lobby_open = flow.shows_lobby_button() && !is_lobby_gear_shown();  // ui/lobby-gear R26
  gear_open = flow.shows_gear_screen_button();
  heading = flow.destination();
  done = flow.progress();
  notice = flow.notice();
  ready_blocked = flow.is_gear_ready_blocked();
  covered = flow.is_covered();  // last, so a new cover is never drawn with the old trip's numbers
}

void remember(void* self, void* movie) {
  for (Handler& known : handlers) {
    if (known.self == self) {
      known.movie = movie;
      return;
    }
  }
  handlers.push_back({self, movie});
}

void __fastcall on_command(void* self, void*, void* movie, const char* name, const char* argument) {
  remember(self, movie);
  const bool kept = name && argument && flow.observe(name, argument);
  publish_screens();
  if (!kept) stock_command(self, movie, name, argument);
}

// False when the handler's movie is gone.
bool raise_on(const Handler& handler, const char* callback, const char* argument) {
  __try {
    stock_command(handler.self, handler.movie, callback, argument);
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

void __cdecl run_frame() {
  update_skirmish_roster();
  // Without records this computer sends no loadout and fills no seat (spec loadout/travel R12).
  if (needs_hero_records() && !read_parsed_hero_units().empty() && load_hero_records()) {
    write_log("hero records loaded without Last Stand");
  }
  if (notice_close_requested.exchange(false)) flow.close_notice();
  if (ready_clicked.exchange(false)) flow.click_blocked_ready();
  if (configure_requested.exchange(false)) flow.request_configure();
  if (skirmish_requested.exchange(false)) flow.request_skirmish(pick_selected_tls_hero());
  const MenuCall call = flow.tick();
  run_lobby_gear(flow.is_in_lobby());
  publish_screens();
  if (call.path.empty()) return;
  const std::vector<Handler> targets = handlers;  // raising a callback can add handlers
  int raised = 0;
  for (const Handler& target : targets) {
    if (raise_on(target, call.path.c_str(), call.argument.c_str())) {
      ++raised;
      continue;
    }
    for (size_t at = 0; at < handlers.size(); ++at) {
      if (handlers[at].self == target.self) {
        handlers.erase(handlers.begin() + at);
        break;
      }
    }
  }
  write_log("menu: raised %s |%s on %d handler(s)", call.path.c_str(), call.argument.c_str(), raised);
}

__declspec(naked) void on_frame() {
  __asm {
    pushfd
    pushad
    call run_frame
    popad
    popfd
    jmp stock_frame
  }
}
}  // namespace

const char* install_menu_hooks(bool offers_old_buttons) {
  if (!offers_old_buttons) flow.switch_off();
  if (!has_code_bytes(kCommand, kCommandPrologue, sizeof(kCommandPrologue))) return "unexpected bytes at 0x681AB0";
  if (!has_code_bytes(kFrame, kFramePrologue, sizeof(kFramePrologue))) return "unexpected bytes at 0x40E25E";
  stock_command = reinterpret_cast<Dispatch>(make_trampoline(kCommand, sizeof(kCommandPrologue)));
  stock_frame = make_trampoline(kFrame, sizeof(kFramePrologue));
  if (!stock_command || !stock_frame) return "no memory for the trampolines";
  if (!patch_code_with_jump(kCommand, sizeof(kCommandPrologue), reinterpret_cast<const void*>(&on_command)) ||
      !patch_code_with_jump(kFrame, sizeof(kFramePrologue), reinterpret_cast<const void*>(&on_frame))) {
    return "cannot write the code";
  }
  return nullptr;
}

bool is_skirmish_lobby_open() { return lobby_open; }

void request_hero_configuration() { configure_requested = true; }

bool is_tls_gear_screen_open() { return gear_open; }

bool is_menu_covered() { return covered; }

Destination covered_destination() { return heading; }

float covered_progress() { return done; }

Notice open_notice() { return notice; }

bool is_gear_ready_blocked() { return ready_blocked; }

void report_blocked_ready_click() { ready_clicked = true; }

void request_notice_close() { notice_close_requested = true; }

void request_skirmish_lobby() { skirmish_requested = true; }
