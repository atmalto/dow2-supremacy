// spec ui/menu-skin R5, R6. Exit code = number of failed tests.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "dds_image.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

std::vector<unsigned char> read_texture(const char* name) {
  std::string path = __FILE__;
  path.erase(path.find("tests"));
  path += "assets\\ui\\";
  path += name;
  std::vector<unsigned char> bytes;
  if (FILE* file = std::fopen(path.c_str(), "rb")) {
    unsigned char part[4096];
    for (size_t got; (got = std::fread(part, 1, sizeof(part), file)) > 0;) bytes.insert(bytes.end(), part, part + got);
    std::fclose(file);
  }
  return bytes;
}
}  // namespace

int main() {
  const std::vector<unsigned char> button = read_texture("btn_back.dds");
  if (button.empty()) {  // R5: the sources may come without the art
    printf("skip dds_image: no files in assets\\ui\n0 failed\n");
    return 0;
  }
  const DdsImage face = parse_dds(button.data(), button.size());
  check(face.is_valid() && face.format == DdsFormat::Dxt5 && face.width == 408 && face.height == 116 &&
            face.row_bytes == 102 * 16 && face.rows == 29 && face.pixels == button.data() + 128,
        "test_r5_the_packed_button_is_a_408x116_dxt5");
  const std::vector<unsigned char> over = read_texture("btn_back_over.dds");
  const std::vector<unsigned char> bar = read_texture("loading_bar.dds");
  const DdsImage strip = parse_dds(bar.data(), bar.size());
  check(parse_dds(over.data(), over.size()).is_valid() && strip.is_valid() && strip.width == 420 && strip.height == 12,
        "test_r5_the_hover_glow_and_the_bar_are_readable");

  check(!parse_dds(button.data(), 100).is_valid(), "test_r6_a_cut_off_header_is_refused");
  check(!parse_dds(button.data(), button.size() / 2).is_valid(), "test_r6_missing_pixels_are_refused");
  std::vector<unsigned char> other = button;
  std::memcpy(other.data() + 84, "DX10", 4);
  check(!parse_dds(other.data(), other.size()).is_valid(), "test_r6_an_unknown_format_is_refused");
  other = button;
  other[0] = 'X';
  check(!parse_dds(other.data(), other.size()).is_valid() && !parse_dds(nullptr, 0).is_valid(),
        "test_r6_what_is_not_a_texture_is_refused");

  printf("%d failed\n", failures);
  return failures;
}
