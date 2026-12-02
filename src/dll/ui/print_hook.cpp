#include "print_hook.h"

#include <windows.h>

#include <mutex>

#include "code_patch.h"
#include "dll_log.h"

namespace {
using PrintHandler = int(__stdcall*)(const char*);

std::mutex guard;  // lines arrive on the script's thread, drawing reads on the renderer's
HudFeed feed;
DWORD received = 0;
bool has_numbers = false;

void keep_hud_line(const char* line) {
  const std::lock_guard<std::mutex> lock(guard);
  if (!feed.read_line(line)) return;
  received = GetTickCount();
  has_numbers = true;
}

PrintHandler stock_dev_print = nullptr;
PrintHandler stock_sim_print = nullptr;

int __stdcall read_dev_print(const char* line) {
  keep_hud_line(line);
  return stock_dev_print(line);
}

int __stdcall read_sim_print(const char* line) {
  keep_hud_line(line);
  return stock_sim_print(line);
}

struct PrintSite {
  const char* module;  // nullptr = the game itself
  std::size_t offset;
  unsigned char code[6];
  std::size_t count;  // whole instructions with no relative address
  PrintHandler replacement;
  PrintHandler* stock;
};

const PrintSite sites[] = {
    // With -dev: DOW2.exe 0x419BCF, mov ecx, [address].
    {nullptr, 0x19BCF, {0x8B, 0x0D, 0xE8, 0x4F, 0x33, 0x01}, 6, &read_dev_print, &stock_dev_print},
    // Without: SimEngine.dll, mov eax, [esp+4]; push eax.
    {"SimEngine.dll", 0x3DF70, {0x8B, 0x44, 0x24, 0x04, 0x50}, 5, &read_sim_print, &stock_sim_print},
};

const char* hook_site(const PrintSite& site) {
  auto* module = reinterpret_cast<unsigned char*>(GetModuleHandleA(site.module));
  if (!module) return "the module is not loaded";
  unsigned char* address = module + site.offset;
  if (!has_code_bytes(address, site.code, site.count)) return "its code differs";
  *site.stock = reinterpret_cast<PrintHandler>(make_trampoline(address, site.count));
  if (!*site.stock) return "no memory";
  if (!patch_code_with_jump(address, site.count, reinterpret_cast<const void*>(site.replacement))) {
    return "cannot write the code";
  }
  return nullptr;
}
}  // namespace

void install_print_hook() {
  for (const PrintSite& site : sites) {
    const char* name = site.module ? site.module : "DOW2.exe";
    const char* refusal = hook_site(site);
    if (refusal) write_log("match panel: %s prints are not read: %s", name, refusal);
    else write_log("match panel: reading %s prints", name);
  }
}

bool read_live_hud(HudRecord& record) {
  const std::lock_guard<std::mutex> lock(guard);
  if (!has_numbers || !is_hud_fresh(received, GetTickCount())) return false;
  record = feed.record();
  return true;
}
