#pragma once

#include <string>
#include <vector>

// Unit blueprint paths. Pure.

// Unit paths compare case-insensitively, with or without ".rbf".
bool is_same_unit(const std::string& one, const std::string& other);
int find_unit(const std::vector<std::string>& units, const std::string& unit);  // -1 when not listed

// The "race_xxx" folder of a blueprint path, or "". Only the switched-off name matching uses it.
std::string race_folder_of(const std::string& hero_path);
