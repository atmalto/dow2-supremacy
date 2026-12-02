#include "loadout_message.h"

#include <cstring>

namespace {
// "SUPL", version, player, the two numbers, the hero's name, then seven slots of id, flag and name. A name is one
// length byte and its characters.
constexpr char kMagic[] = {'S', 'U', 'P', 'L'};
constexpr char kVersion = 1;

template <typename Value>
void put(std::string& bytes, const Value& value) {
  bytes.append(reinterpret_cast<const char*>(&value), sizeof(value));
}

bool put_name(std::string& bytes, const std::string& name) {
  if (name.size() > 255) return false;
  bytes.push_back(static_cast<char>(name.size()));
  bytes += name;
  return true;
}

// Reads forward and never past the end.
class ByteReader {
 public:
  ByteReader(const void* bytes, std::size_t length) : at_(static_cast<const char*>(bytes)), left_(length) {}

  bool take(void* into, std::size_t count) {
    if (count > left_) return false;
    std::memcpy(into, at_, count);
    at_ += count;
    left_ -= count;
    return true;
  }

  bool take_name(std::string& name) {
    unsigned char length = 0;
    if (!take(&length, 1) || length > left_) return false;
    name.assign(at_, length);
    at_ += length;
    left_ -= length;
    return true;
  }

  bool is_finished() const { return left_ == 0; }

 private:
  const char* at_;
  std::size_t left_;
};
}  // namespace

std::string encode_loadout(const HeroLoadoutRecord& record) {
  std::string bytes(kMagic, sizeof(kMagic));
  bytes.push_back(kVersion);
  put(bytes, record.player);
  put(bytes, record.value_at_4);
  put(bytes, record.value_at_8);
  if (!put_name(bytes, record.hero)) return std::string();
  for (const WargearRecord& slot : record.wargear) {
    put(bytes, slot.id);
    put(bytes, slot.flag);
    if (!put_name(bytes, slot.name)) return std::string();
  }
  return bytes;
}

bool decode_loadout(const void* bytes, std::size_t length, HeroLoadoutRecord& record) {
  if (!bytes) return false;
  ByteReader reader(bytes, length);
  char magic[sizeof(kMagic)];
  char version = 0;
  HeroLoadoutRecord read;
  if (!reader.take(magic, sizeof(magic)) || std::memcmp(magic, kMagic, sizeof(magic)) != 0) return false;
  if (!reader.take(&version, 1) || version != kVersion) return false;
  if (!reader.take(&read.player, sizeof(read.player))) return false;
  if (!reader.take(&read.value_at_4, 4) || !reader.take(&read.value_at_8, 4)) return false;
  if (!reader.take_name(read.hero)) return false;
  for (WargearRecord& slot : read.wargear) {
    if (!reader.take(&slot.id, 2) || !reader.take(&slot.flag, 1) || !reader.take_name(slot.name)) return false;
  }
  if (!reader.is_finished()) return false;
  record = read;
  return true;
}
