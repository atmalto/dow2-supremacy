// spec loadout/wargear-save: which file the game's Last Stand save is read from and written to under -supremacy.
#include <cstdio>
#include <cstring>

#include "save_name.h"

namespace {
int failures = 0;

void check(const char* got, const char* wanted, const char* name) {
  const bool held = std::strcmp(got, wanted) == 0;
  std::printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}
}  // namespace

int main() {
  check(save_to_write("LastStand.sav"), "supremacyTLS.sav", "test_r10_the_save_is_written_to_our_file");
  check(save_to_write("other.dat"), "other.dat", "test_r10_other_user_data_keeps_its_name");
  check(save_to_read("LastStand.sav", true), "supremacyTLS.sav", "test_r11_our_file_is_read_when_there");
  check(save_to_read("LastStand.sav", false), "LastStand.sav", "test_r11_without_it_the_stock_save_is_read");
  check(save_to_read("other.dat", true), "other.dat", "test_r11_other_user_data_is_read_as_asked");
  return failures;
}
