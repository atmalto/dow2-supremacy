// The DLL stands in for version.dll (spec loadout/seat-dll R1): every export jumps to the system's own.
#include "version_forward.h"

#include <windows.h>

#include <string>

#define VERSION_EXPORTS(X)                                                                                     \
  X(0, GetFileVersionInfoA) X(1, GetFileVersionInfoByHandle) X(2, GetFileVersionInfoExA)                       \
  X(3, GetFileVersionInfoExW) X(4, GetFileVersionInfoSizeA) X(5, GetFileVersionInfoSizeExA)                    \
  X(6, GetFileVersionInfoSizeExW) X(7, GetFileVersionInfoSizeW) X(8, GetFileVersionInfoW) X(9, VerFindFileA)   \
  X(10, VerFindFileW) X(11, VerInstallFileA) X(12, VerInstallFileW) X(13, VerLanguageNameA)                    \
  X(14, VerLanguageNameW) X(15, VerQueryValueA) X(16, VerQueryValueW)

namespace {
FARPROC system_exports[17];
}

#define THUNK(index, name)                                       \
  extern "C" __declspec(naked) void forward_##name() {           \
    __asm { jmp dword ptr [system_exports + index * 4] }         \
  }                                                              \
  __pragma(comment(linker, "/export:" #name "=_forward_" #name))
VERSION_EXPORTS(THUNK)

bool load_system_version_dll() {
  char directory[MAX_PATH];
  if (!GetSystemDirectoryA(directory, MAX_PATH)) return false;
  HMODULE system = LoadLibraryA((std::string(directory) + "\\version.dll").c_str());
  if (!system) return false;
#define RESOLVE(index, name) system_exports[index] = GetProcAddress(system, #name);
  VERSION_EXPORTS(RESOLVE)
  return true;
}
