#pragma once

#include <d3d9.h>

// Draws the match panel over the game's frame while the match feeds it, and takes the clicks on its button (spec
// ui/match-hud). Positions are back buffer pixels.
void draw_match_hud(IDirect3DDevice9* device, int cursor_x, int cursor_y);
// True when the press or release is the panel's, so the game must not get it (R11).
bool press_match_hud(int x, int y);
bool release_match_hud(int x, int y);
