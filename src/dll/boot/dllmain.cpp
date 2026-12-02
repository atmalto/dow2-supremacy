// version.dll proxy that fills the Last Stand seat record when the match asks for it (spec loadout/seat-dll).
#include <windows.h>

#include <cstring>

#include "dll_log.h"
#include "launch_option.h"
#include "lobby_gear_run.h"
#include "menu_buttons.h"
#include "menu_hooks.h"
#include "player_data_hook.h"
#include "print_hook.h"
#include "roster_watch.h"
#include "save_redirect.h"
#include "saved_race.h"
#include "session_channel.h"
#include "skirmish_roster.h"
#include "version_forward.h"
#include "wargear_save.h"

namespace {
const char* hook_refusal = nullptr;
const char* channel_refusal = nullptr;
const char* menu_refusal = nullptr;
const char* hero_list_refusal = nullptr;
const char* gear_refusal = nullptr;
const char* save_refusal = nullptr;
const char* race_refusal = nullptr;
const char* redirect_refusal = nullptr;
bool supremacy = false;  // started with -supremacy (spec ui/lobby-gear R1)

bool is_game_process() {
  char path[MAX_PATH];
  if (!GetModuleFileNameA(nullptr, path, MAX_PATH)) return false;
  const char* name = strrchr(path, '\\');
  return name && _stricmp(name + 1, "DOW2.exe") == 0;
}

// Whether no other copy of this DLL got into this game first (spec loadout/seat-dll R1b). The mutex is kept to the end.
bool is_first_copy() {
  char name[64];
  wsprintfA(name, "supremacy_dll_%lu", GetCurrentProcessId());
  return CreateMutexA(nullptr, FALSE, name) && GetLastError() != ERROR_ALREADY_EXISTS;
}

// The log needs the shell, which must not be called while the loader holds its lock.
DWORD WINAPI report_start(LPVOID) {
  // First: the renderer creates Direct3D shortly after the start.
  const char* button_refusal = menu_refusal ? "no menu hooks" : install_menu_buttons();
  start_log();
  if (hook_refusal) write_log("hook not installed: %s", hook_refusal);
  else write_log("hook installed");
  if (channel_refusal) write_log("loadouts do not travel: %s", channel_refusal);
  else write_log("loadout channel installed");
  if (menu_refusal) write_log("menus left stock: %s", menu_refusal);
  else write_log("menu hooks installed");
  if (button_refusal) write_log("no menu buttons: %s", button_refusal);
  if (hero_list_refusal) write_log("no Last Stand heroes in skirmish: %s", hero_list_refusal);
  else write_log("hero list hook installed");
  install_print_hook();
  if (save_refusal) write_log("wargear save: off, %s", save_refusal);
  else write_log("wargear save: ready");
  if (race_refusal) write_log("saved race: left stock, %s", race_refusal);
  else write_log("saved race: ready");
  if (!supremacy) write_log("last stand save: stock file, no -supremacy");
  else if (redirect_refusal) write_log("last stand save: stock file, %s", redirect_refusal);
  else write_log("last stand save: own file ready");
  if (!supremacy) write_log("lobby gear: off, no -supremacy");
  else if (menu_refusal) write_log("lobby gear: off, no menu hooks");
  else if (gear_refusal) write_log("lobby gear: off, %s", gear_refusal);
  else write_log("lobby gear: on");
  watch_roster();
  return 0;
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason != DLL_PROCESS_ATTACH) return TRUE;
  DisableThreadLibraryCalls(module);
  if (!load_system_version_dll()) return FALSE;
  if (is_game_process() && is_first_copy()) {
    hook_refusal = install_player_data_hook();
    channel_refusal = install_session_channel();
    supremacy = has_launch_option(GetCommandLineA(), "-supremacy");
    menu_refusal = install_menu_hooks(!supremacy);
    hero_list_refusal = install_skirmish_roster();
    if (supremacy && !menu_refusal) gear_refusal = prepare_lobby_gear();
    save_refusal = install_wargear_save();  // before the game loads its data (spec loadout/wargear-save R3a)
    race_refusal = install_saved_race();
    if (supremacy) redirect_refusal = install_save_redirect();
    HANDLE reporter = CreateThread(nullptr, 0, report_start, nullptr, 0, nullptr);
    if (reporter) CloseHandle(reporter);
  }
  return TRUE;
}
