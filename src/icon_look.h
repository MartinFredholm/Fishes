#pragma once

#include "raylib.h"

// Lengths are fractions of the icon square's side.
struct IconLookParams {
    float curve_depth;   // [rad], see iconSpine
    float rotation;      // [rad], of the spine's chord from +x toward +y
    float shark_margin;
    float tile_inset;
    float tile_roundness; // raylib's DrawRectangleRounded roundness
    Color background;
    int supersampling;   // render size over icon size
};
