#pragma once

#include <cstddef>

enum class DdsFormat { Dxt1, Dxt3, Dxt5, Bgra32 };

// The top level of a .dds texture, pointing into the file's bytes (spec ui/menu-skin R5).
struct DdsImage {
  unsigned width = 0;
  unsigned height = 0;
  DdsFormat format = DdsFormat::Bgra32;
  const unsigned char* pixels = nullptr;
  std::size_t row_bytes = 0;  // of one row of pixels, or of 4x4 blocks
  unsigned rows = 0;
  bool is_valid() const { return pixels != nullptr; }
};

// Invalid for anything but a whole DXT1/3/5 or 32-bit BGRA texture.
DdsImage parse_dds(const void* bytes, std::size_t size);
