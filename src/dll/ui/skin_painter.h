#pragma once

#include <d3d9.h>

#include "overlay_layout.h"
#include "tls_flow.h"

// The DLL's drawings in the game's look (spec ui/menu-skin).
// A bottom-row button; returns the area it takes, for clicks and hovering.
ScreenRect draw_skinned_button(IDirect3DDevice9* device, const char* label, float centre_x, int cursor_x,
                               int cursor_y);
// The dimmed screen with a one-line notice over it; returns the area of its "Close" button.
ScreenRect draw_notice(IDirect3DDevice9* device, const char* text, int cursor_x, int cursor_y);
// The whole frame: black, where the player is going, and the loading bar.
void draw_loading_screen(IDirect3DDevice9* device, Destination destination, float progress);
