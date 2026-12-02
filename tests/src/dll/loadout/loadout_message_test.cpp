// spec loadout/travel R2, R3. Exit code = number of failed tests.
#include <cstdio>
#include <string>

#include "loadout_message.h"
#include "received_loadouts.h"

namespace {
int failures = 0;

void check(bool held, const char* name) {
  printf("%s %s\n", held ? "ok  " : "FAIL", name);
  if (!held) ++failures;
}

HeroLoadoutRecord marine(std::uint64_t player) {
  HeroLoadoutRecord record;
  record.player = player;
  record.value_at_4 = 0x41200000;
  record.value_at_8 = 7;
  record.hero = "sbps\\core\\race_marine\\survive\\tactical_marine_hero";
  record.wargear[0] = {41, 1, "wargear\\weapons\\bolter_hero"};
  record.wargear[2] = {907, 0, "wargear\\armor\\power_bionic"};
  return record;
}

bool same_wargear(const HeroLoadoutRecord& one, const HeroLoadoutRecord& other) {
  for (std::size_t at = 0; at < one.wargear.size(); ++at) {
    const WargearRecord& a = one.wargear[at];
    const WargearRecord& b = other.wargear[at];
    if (a.id != b.id || a.flag != b.flag || a.name != b.name) return false;
  }
  return true;
}

bool decodes(const std::string& bytes, HeroLoadoutRecord& record) {
  return decode_loadout(bytes.data(), bytes.size(), record);
}
}  // namespace

int main() {
  const HeroLoadoutRecord sent = marine(0x1122334455667788ull);
  const std::string bytes = encode_loadout(sent);
  HeroLoadoutRecord got;
  check(decodes(bytes, got) && got.player == sent.player && got.value_at_4 == sent.value_at_4 &&
            got.value_at_8 == 7 && got.hero == sent.hero && same_wargear(got, sent),
        "test_r2_a_hero_survives_the_round_trip");
  check(!bytes.empty() && bytes.size() < 1000, "test_r2_one_hero_fits_one_packet");

  HeroLoadoutRecord oversized = sent;
  oversized.hero.assign(256, 'x');
  check(encode_loadout(oversized).empty(), "test_r2_a_name_over_255_is_not_encoded");

  bool every_cut_refused = true;
  for (std::size_t length = 0; length < bytes.size(); ++length) {
    every_cut_refused = every_cut_refused && !decodes(bytes.substr(0, length), got);
  }
  check(every_cut_refused, "test_r3_every_truncation_is_refused");
  check(!decodes(bytes + "x", got), "test_r3_extra_bytes_are_refused");

  std::string wrong = bytes;
  wrong[0] = 'X';
  check(!decodes(wrong, got), "test_r3_wrong_magic_is_refused");
  wrong = bytes;
  wrong[4] = 9;
  check(!decodes(wrong, got), "test_r3_wrong_version_is_refused");
  check(!decode_loadout(nullptr, 100, got), "test_r3_no_bytes_is_refused");

  ReceivedLoadouts store;
  check(store.keep(sent) && store.find(sent.player, sent.hero, got) && got.hero == sent.hero,
        "test_r3_kept_by_sender_and_hero");
  check(!store.find(sent.player, "sbps\\nothing", got) && !store.find(1, sent.hero, got),
        "test_r3_other_hero_or_sender_is_not_found");
  HeroLoadoutRecord changed = sent;
  changed.wargear[0] = {42, 1, "wargear\\weapons\\bolt_pistol"};
  store.keep(changed);
  check(store.size() == 1 && store.find(sent.player, sent.hero, got) && same_wargear(got, changed),
        "test_r3_newest_replaces_older");
  HeroLoadoutRecord nameless = sent;
  nameless.hero.clear();
  check(!store.keep(nameless), "test_r3_a_record_without_a_hero_is_not_kept");
  for (std::uint64_t player = 1; player <= 400; ++player) store.keep(marine(player));
  check(store.size() == ReceivedLoadouts::kLimit && ReceivedLoadouts::kLimit == 256, "test_r3_at_most_256_are_kept");
  return failures;
}
