// spec loadout/travel R11. Exit code = number of failed tests.
#include <cstdio>
#include <string>
#include <vector>

#include "mock_player.h"

namespace {
const std::string kFarseer = "sbps\\core\\race_eldar\\survive\\farseer_hero";
const std::string kWarlock = "sbps\\core\\race_eldar\\warlock";
const std::string kMarine = "sbps\\core\\race_marine\\survive\\tactical_marine_hero";
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

HeroLoadoutRecord hero(const std::string& path, std::uint16_t first_item) {
  HeroLoadoutRecord record;
  record.player = 11;
  record.hero = path;
  record.value_at_4 = 5;
  record.wargear[1] = {first_item, 1, "item_a"};
  record.wargear[3] = {static_cast<std::uint16_t>(first_item + 1), 0, "item_b"};
  return record;
}

int items_in(const HeroLoadoutRecord& record) {
  int count = 0;
  for (const WargearRecord& item : record.wargear) count += item.name.empty() ? 0 : 1;
  return count;
}
}  // namespace

int main() {
  const std::vector<HeroLoadoutRecord> sent = {hero(kFarseer, 10), hero(kWarlock, 20), hero(kMarine, 30)};
  const std::vector<HeroLoadoutRecord> mock = make_mock_heroes(sent);

  check(mock.size() == 3, "test_r11_each_hero_sent_has_a_mock");
  check(mock.size() == 3 && mock[0].player == kMockPlayerId && mock[2].player == kMockPlayerId,
        "test_r11_mock_heroes_carry_the_made_up_identity");
  check(mock.size() == 3 && mock[0].hero == kFarseer && mock[1].hero == kWarlock && mock[2].hero == kMarine,
        "test_r11_a_mock_is_of_the_same_hero");
  check(mock.size() == 3 && items_in(mock[2]) == 1 && mock[2].wargear[1].id == 30 && mock[2].wargear[3].id == 0xFFFF &&
            mock[2].value_at_4 == 5,
        "test_r11_a_mock_keeps_just_the_first_item");
  check(make_mock_heroes({}).empty(), "test_r11_nothing_sent_makes_no_mock");
  return failures;
}
