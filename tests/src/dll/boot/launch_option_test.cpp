// spec ui/lobby-gear R1, R22. Exit code = number of failed tests.
#include <cstdio>

#include "launch_option.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}
}  // namespace

int main() {
  check(has_launch_option("\"C:\\Games\\DOW2.exe\" -window -supremacy -dev", "-supremacy"),
        "test_r1_the_option_is_found");
  check(has_launch_option("DOW2.exe -SUPREMACY", "-supremacy"), "test_r1_in_any_case");
  check(!has_launch_option("DOW2.exe -window -nomovies", "-supremacy") && !has_launch_option("", "-supremacy"),
        "test_r22_without_the_option_new_is_off");
  check(!has_launch_option("DOW2.exe -supremacyx", "-supremacy") &&
            !has_launch_option("DOW2.exe -modname -supremacy2", "-supremacy"),
        "test_r1_only_the_whole_word");
  check(!has_launch_option("\"C:\\my -supremacy copy\\DOW2.exe\" -window", "-supremacy"),
        "test_r1_the_programs_own_path_does_not_count");
  printf("%d failed\n", failures);
  return failures;
}
