#pragma once

#include "shark_body.h"
#include <vector>

// Meters, nose at node 0, y down, chord along +x. curve_depth [rad] is the
// amplitude of the segments' angle to the chord.
std::vector<Vector2> iconSpine(int node_count, float length, float curve_depth);

// pixel = meters · scale + offset.
struct IconPlacement {
    float scale;   // [px/m]
    Vector2 offset; // [px]
};

IconPlacement fitToIcon(const BodyShape &shape, float side, float margin);
