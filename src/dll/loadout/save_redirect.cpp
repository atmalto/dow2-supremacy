#include "save_redirect.h"

#include <windows.h>

#include "code_patch.h"
#include "dll_log.h"
#include "save_name.h"

namespace {
// DOW2.exe, never relocated. Where the Steam title data jobs turn the file name into bytes for Steam.
unsigned char* const kReadName = reinterpret_cast<unsigned char*>(0x4E8CB5);
unsigned char* const kWriteName = reinterpret_cast<unsigned char*>(0x4E93B2);
const unsigned char kConvertCall[] = {0xFF, 0x15, 0x88, 0x73, 0xF8, 0x00};  // call [WideCharToMultiByte]

// The game's import of SteamRemoteStorage(), and FileExists in its virtual table.
using RemoteStorage = void*(__cdecl*)();
using FileExists = bool(__thiscall*)(void* storage, const char* name);
RemoteStorage* const kRemoteStorage = reinterpret_cast<RemoteStorage*>(0xF895B8);
constexpr int kFileExistsSlot = 6;

using Convert = decltype(&WideCharToMultiByte);

bool steam_has(const char* name) {
  void* const storage = (*kRemoteStorage)();
  return storage && reinterpret_cast<FileExists>((*static_cast<void***>(storage))[kFileExistsSlot])(storage, name);
}

// Puts `chosen` into the job's name buffer in place of the name it converted.
void rename(char* name, int bytes, const char* chosen, const char* action) {
  if (chosen == name) return;
  write_log("last stand save: %s %s", action, chosen);
  strncpy_s(name, bytes, chosen, _TRUNCATE);
}

int WINAPI convert_read_name(UINT page, DWORD flags, LPCWCH wide, int count, LPSTR name, int bytes, LPCCH fallback,
                             LPBOOL used) {
  const int written = WideCharToMultiByte(page, flags, wide, count, name, bytes, fallback, used);
  if (written > 0) rename(name, bytes, save_to_read(name, steam_has(kOwnSave)), "reading");
  return written;
}

int WINAPI convert_write_name(UINT page, DWORD flags, LPCWCH wide, int count, LPSTR name, int bytes, LPCCH fallback,
                              LPBOOL used) {
  const int written = WideCharToMultiByte(page, flags, wide, count, name, bytes, fallback, used);
  if (written > 0) rename(name, bytes, save_to_write(name), "writing");
  return written;
}

// What the patched calls read their target from.
Convert read_target = &convert_read_name;
Convert write_target = &convert_write_name;
}  // namespace

const char* install_save_redirect() {
  if (!has_code_bytes(kReadName, kConvertCall, sizeof(kConvertCall))) return "unexpected bytes at 0x4E8CB5";
  if (!has_code_bytes(kWriteName, kConvertCall, sizeof(kConvertCall))) return "unexpected bytes at 0x4E93B2";
  // Writing first: a run that reads the stock save must never write it.
  if (!patch_import_call(kWriteName, &write_target) || !patch_import_call(kReadName, &read_target)) {
    return "cannot write the Steam jobs' code";
  }
  return nullptr;
}
