#include "dds_image.h"

#include <cstdint>
#include <cstring>

namespace {
constexpr std::size_t kHeaderBytes = 128;  // magic and DDS_HEADER

std::uint32_t read_word(const unsigned char* bytes, std::size_t at) {
  std::uint32_t word = 0;
  std::memcpy(&word, bytes + at, sizeof(word));
  return word;
}
}  // namespace

DdsImage parse_dds(const void* bytes, std::size_t size) {
  const auto* file = static_cast<const unsigned char*>(bytes);
  DdsImage image;
  if (!file || size < kHeaderBytes || std::memcmp(file, "DDS ", 4) != 0 || read_word(file, 4) != 124) return {};
  image.height = read_word(file, 12);
  image.width = read_word(file, 16);
  if (!image.width || !image.height || image.width > 4096 || image.height > 4096) return {};

  std::size_t block = 0;  // bytes of a 4x4 block; 0 for plain pixels
  if (std::memcmp(file + 84, "DXT1", 4) == 0) {
    image.format = DdsFormat::Dxt1;
    block = 8;
  } else if (std::memcmp(file + 84, "DXT3", 4) == 0) {
    image.format = DdsFormat::Dxt3;
    block = 16;
  } else if (std::memcmp(file + 84, "DXT5", 4) == 0) {
    image.format = DdsFormat::Dxt5;
    block = 16;
  } else if (read_word(file, 84) != 0 || read_word(file, 88) != 32 || read_word(file, 92) != 0x00FF0000) {
    return {};
  }
  image.row_bytes = block ? (image.width + 3) / 4 * block : image.width * 4;
  image.rows = block ? (image.height + 3) / 4 : image.height;
  if (size - kHeaderBytes < image.row_bytes * image.rows) return {};
  image.pixels = file + kHeaderBytes;
  return image;
}
