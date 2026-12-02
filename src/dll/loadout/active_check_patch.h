#pragma once

// LastStand_GetPlayerData refuses to answer unless IsActive is on (cmp/je at 0x833079). The patch lets it
// answer while an OpenActiveCheck exists as well, without writing IsActive (seat-dll R3).
bool has_expected_active_check();
bool patch_active_check();

class OpenActiveCheck {
 public:
  OpenActiveCheck();
  ~OpenActiveCheck();
  OpenActiveCheck(const OpenActiveCheck&) = delete;
  OpenActiveCheck& operator=(const OpenActiveCheck&) = delete;
};
