#include "seat_choice.h"

#include <cstring>

#include "mock_player.h"
#include "unit_path.h"

namespace {
constexpr int kSeats = 8;

SeatChoice refuse(const char* reason) {
  SeatChoice choice;
  choice.refusal = reason;
  return choice;
}

// The sender's loadout for a seat's hero: that hero's own, else that of a hero the map gives it (R18).
bool find_loadout(const ReceivedLoadouts& received, std::uint64_t sender, const std::string& hero, const HeroMap& map,
                  HeroLoadoutRecord& loadout) {
  if (hero.empty()) return false;
  if (received.find(sender, hero, loadout)) return true;
  for (const HeroMapLineRecord& line : map) {
    if (is_same_unit(line.skirmish, hero) && received.find(sender, line.last_stand, loadout)) return true;
  }
  return false;
}

// The one AI seat a one-computer test fills: the first `sender` has a loadout for, or -1.
int test_seat(const std::vector<MatchPlayerRecord>& players, const ReceivedLoadouts& received, std::uint64_t sender,
              const HeroMap& map) {
  HeroLoadoutRecord unused;
  for (int seat = 0; seat < static_cast<int>(players.size()) && seat < kSeats; ++seat) {
    if (!players[seat].human && find_loadout(received, sender, players[seat].hero, map, unused)) return seat;
  }
  return -1;
}
}  // namespace

std::string folder_of_race(const std::vector<RaceFolderRecord>& races, const std::string& race_name) {
  for (const RaceFolderRecord& race : races) {
    std::string name = race.group.substr(race.group.rfind('\\') + 1);
    name = name.substr(0, name.rfind(".rbf"));
    if (_stricmp(name.c_str(), race_name.c_str()) == 0) return race.folder;
  }
  return std::string();
}

bool is_human_player_type(int type) { return type == 0 || type == 3; }

SeatChoice choose_seat(bool is_active, const std::vector<MatchPlayerRecord>& players, const ReceivedLoadouts& received,
                       int player_id, AiSeatTest ai_test, const HeroMap& map) {
  if (is_active) return refuse("Last Stand is active");

  SeatChoice choice;
  std::uint64_t first_human = 0;
  for (size_t at = 0; at < players.size(); ++at) {
    if (choice.seat < 0 && players[at].id == player_id) choice.seat = static_cast<int>(at);
    if (!first_human && players[at].human) first_human = players[at].online_id;
  }
  if (choice.seat < 0) return refuse("player is not in the match");
  if (choice.seat >= kSeats) return refuse("seat is past the 8 records");

  const MatchPlayerRecord& player = players[choice.seat];
  std::uint64_t sender = player.online_id;
  if (!player.human) {
    sender = ai_test == AiSeatTest::MockPlayer ? kMockPlayerId : first_human;
    if (ai_test == AiSeatTest::Off || choice.seat != test_seat(players, received, sender, map)) {
      return refuse("AI player");
    }
  }
  if (player.hero.empty()) return refuse("the army's hero list lacks the player's entry");
  if (!find_loadout(received, sender, player.hero, map, choice.loadout)) {
    return refuse("no loadout received from this player for the hero");
  }
  return choice;
}
