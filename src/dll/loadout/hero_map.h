#pragma once

#include <string>
#include <vector>

// Hand-written skirmish unit to Last Stand unit pairs (spec ui/lobby-gear R38-R42). No game or file access.
struct HeroMapLineRecord {
  std::string skirmish;
  std::string last_stand;
};
using HeroMap = std::vector<HeroMapLineRecord>;

// `skirmish = last stand` lines; blank lines, '#' lines and lines without both sides are skipped.
HeroMap parse_hero_map(const std::string& text);

// The index in `heroes` the map gives the picked unit, or -1 when no line of its names one of them.
int find_mapped_hero(const HeroMap& map, const std::string& picked_unit, const std::vector<std::string>& heroes);

// The map's Last Stand units that are not among `heroes`.
std::vector<std::string> unknown_map_heroes(const HeroMap& map, const std::vector<std::string>& heroes);
