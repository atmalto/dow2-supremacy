#include "mock_player.h"

namespace {
void keep_only_first_item(HeroLoadoutRecord& hero) {
  bool found = false;
  for (WargearRecord& item : hero.wargear) {
    if (found) item = WargearRecord();
    if (!item.name.empty()) found = true;
  }
}
}  // namespace

std::vector<HeroLoadoutRecord> make_mock_heroes(const std::vector<HeroLoadoutRecord>& sent) {
  std::vector<HeroLoadoutRecord> mock = sent;
  for (HeroLoadoutRecord& hero : mock) {
    keep_only_first_item(hero);
    hero.player = kMockPlayerId;
  }
  return mock;
}
