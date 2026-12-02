#pragma once

#include <algorithm>
#include <vector>

// The armies of the running game, by race number (spec lobby/saved-race).
struct ArmyListRecord {
  std::vector<int> ids;
  int hidden_tau;  // left out of Select Hero's army list; 255 when the game keeps none
  int hidden_necron;
  int eldar;
};

// The army to use for the saved one; -1 means nothing is saved.
inline int army_for_saved(int saved, const ArmyListRecord& armies) {
  const auto is_race = [&armies](int id) { return std::find(armies.ids.begin(), armies.ids.end(), id) != armies.ids.end(); };
  if (saved == -1 || !is_race(armies.eldar)) return saved;
  const bool offered = is_race(saved) && saved != armies.hidden_tau && saved != armies.hidden_necron;
  return offered ? saved : armies.eldar;
}
