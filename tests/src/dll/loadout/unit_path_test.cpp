// spec ui/lobby-gear R38 (unit paths). Exit code = number of failed tests.
#include <cstdio>
#include <string>
#include <vector>

#include "unit_path.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}
const std::string kMek = "sbps\\core\\race_ork\\survive\\mekboy_hero";
}  // namespace

int main() {
  check(is_same_unit(kMek, "SBPS\\core\\race_ork\\survive\\Mekboy_Hero.rbf"), "test_r38_case_and_extension_do_not_matter");
  check(!is_same_unit(kMek, "sbps\\core\\race_ork\\mekboy_hero") && !is_same_unit(kMek, ""),
        "test_r38_another_path_is_another_unit");
  check(find_unit({"a", kMek}, kMek + ".rbf") == 1 && find_unit({"a"}, kMek) == -1 && find_unit({}, kMek) == -1,
        "test_r38_a_unit_is_found_by_its_path");
  check(race_folder_of(kMek) == "race_ork" && race_folder_of("sbps\\squats\\hero").empty() &&
            race_folder_of("sbps\\race_ork").empty(),
        "test_r16_switched_off_race_folder_of_a_path");
  printf("%d failed\n", failures);
  return failures;
}
