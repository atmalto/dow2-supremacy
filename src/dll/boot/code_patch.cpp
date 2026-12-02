#include "code_patch.h"

#include <windows.h>

#include <cstring>

void** find_import(HMODULE module, const char* library, const char* function) {
  auto* base = reinterpret_cast<unsigned char*>(module);
  const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
  const auto* headers = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
  const DWORD imports = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
  if (!imports) return nullptr;
  for (auto* from = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + imports); from->Name; ++from) {
    if (_stricmp(reinterpret_cast<const char*>(base + from->Name), library) != 0 || !from->OriginalFirstThunk) continue;
    auto* name = reinterpret_cast<const IMAGE_THUNK_DATA*>(base + from->OriginalFirstThunk);
    auto* entry = reinterpret_cast<IMAGE_THUNK_DATA*>(base + from->FirstThunk);
    for (; name->u1.AddressOfData; ++name, ++entry) {
      if (IMAGE_SNAP_BY_ORDINAL(name->u1.Ordinal)) continue;
      const auto* by_name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + name->u1.AddressOfData);
      if (std::strcmp(reinterpret_cast<const char*>(by_name->Name), function) == 0) {
        return reinterpret_cast<void**>(&entry->u1.Function);
      }
    }
  }
  return nullptr;
}

bool has_code_bytes(const unsigned char* address, const unsigned char* expected, std::size_t count) {
  return std::memcmp(address, expected, count) == 0;
}

void write_jump(unsigned char* from, const void* to) {
  const int distance = static_cast<int>(static_cast<const unsigned char*>(to) - (from + 5));
  from[0] = 0xE9;
  std::memcpy(from + 1, &distance, 4);
}

void* make_trampoline(const unsigned char* address, std::size_t count) {
  auto* code = static_cast<unsigned char*>(
      VirtualAlloc(nullptr, count + 5, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
  if (!code) return nullptr;
  std::memcpy(code, address, count);
  write_jump(code + count, address + count);
  return code;
}

bool patch_code_byte(unsigned char* address, unsigned char value) {
  DWORD protection = 0;
  if (!VirtualProtect(address, 1, PAGE_EXECUTE_READWRITE, &protection)) return false;
  *address = value;
  VirtualProtect(address, 1, protection, &protection);
  FlushInstructionCache(GetCurrentProcess(), address, 1);
  return true;
}

bool patch_call_target(unsigned char* call, const void* to) {
  DWORD protection = 0;
  if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &protection)) return false;
  const int distance = static_cast<int>(static_cast<const unsigned char*>(to) - (call + 5));
  std::memcpy(call + 1, &distance, 4);
  VirtualProtect(call, 5, protection, &protection);
  FlushInstructionCache(GetCurrentProcess(), call, 5);
  return true;
}

bool patch_import_call(unsigned char* call, const void* slot) {
  DWORD protection = 0;
  if (!VirtualProtect(call, 6, PAGE_EXECUTE_READWRITE, &protection)) return false;
  std::memcpy(call + 2, &slot, 4);
  VirtualProtect(call, 6, protection, &protection);
  FlushInstructionCache(GetCurrentProcess(), call, 6);
  return true;
}

bool patch_code_with_jump(unsigned char* address, std::size_t count, const void* to) {
  DWORD protection = 0;
  if (!VirtualProtect(address, count, PAGE_EXECUTE_READWRITE, &protection)) return false;
  write_jump(address, to);
  std::memset(address + 5, 0x90, count - 5);
  VirtualProtect(address, count, protection, &protection);
  FlushInstructionCache(GetCurrentProcess(), address, count);
  return true;
}
