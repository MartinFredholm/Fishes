#include "icon_geometry.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

// Each segment's angle to the chord is depth · cos(2π·s) at the segment's
// middle s, the same for a segment and its mirror, which makes the spine
// point-symmetric and its curvature an S.
std::vector<Vector2> iconSpine(int node_count, float length, float curve_depth) {
    int segments = node_count - 1;
    float segment_length = length / segments;
    std::vector<Vector2> spine(node_count);
    spine[0] = {0.0f, 0.0f};
    for (int i = 0; i < segments; ++i) {
        float s = (i + 0.5f) / segments;
        float angle = curve_depth * std::cos(2.0f * PI * s);
        spine[i + 1] = spine[i] + Vector2{std::cos(angle), std::sin(angle)} *
                                      segment_length;
    }
    return spine;
}

namespace {

struct Bounds {
    Vector2 min;
    Vector2 max;
};

void extend(Bounds &bounds, const std::vector<Vector2> &points) {
    for (Vector2 p : points) {
        bounds.min = Vector2Min(bounds.min, p);
        bounds.max = Vector2Max(bounds.max, p);
    }
}

Bounds shapeBounds(const BodyShape &shape) {
    Bounds bounds = {shape.left[0], shape.left[0]};
    extend(bounds, shape.left);
    extend(bounds, shape.right);
    for (const std::vector<Vector2> &part : shape.rigid_parts)
        extend(bounds, part);
    for (const std::vector<Vector2> &eye : shape.eye_bumps)
        extend(bounds, eye);
    for (const SpineStrip &fin : shape.dorsal_fins) {
        extend(bounds, fin.left);
        extend(bounds, fin.right);
    }
    return bounds;
}

} // namespace

IconPlacement fitToIcon(const BodyShape &shape, float side, float margin) {
    Bounds bounds = shapeBounds(shape);
    Vector2 extent = bounds.max - bounds.min;
    float scale = (side - 2.0f * margin) / std::max(extent.x, extent.y);
    Vector2 centre = (bounds.min + bounds.max) / 2.0f;
    Vector2 square_centre = {side / 2.0f, side / 2.0f};
    return {scale, square_centre - centre * scale};
}
