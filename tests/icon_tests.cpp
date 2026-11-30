#include "doctest/doctest.h"

#include "icon_geometry.h"
#include "test_support.h"
#include <array>
#include <cmath>
#include <vector>

namespace {

struct SpineCase {
    int node_count;
    float curve_depth; // [rad]
};

constexpr std::array<SpineCase, 4> SPINE_CASES = {
    {{9, 0.4f}, {9, 1.0f}, {24, 0.4f}, {24, 1.0f}}};
constexpr std::array<int, 2> NODE_COUNTS = {9, 24};

float spineTolerance() { return 1e-4f * L; }

Vector2 midpoint(Vector2 a, Vector2 b) {
    return {(a.x + b.x) / 2, (a.y + b.y) / 2};
}

float distanceToLine(Vector2 p, Vector2 a, Vector2 b) {
    float dx = b.x - a.x, dy = b.y - a.y;
    return std::abs(dx * (p.y - a.y) - dy * (p.x - a.x)) /
           std::sqrt(dx * dx + dy * dy);
}

} // namespace

TEST_SUITE("icon spine") {
    TEST_CASE("every segment is L / (n - 1) long") {
        for (SpineCase c : SPINE_CASES) {
            CAPTURE(c.node_count);
            CAPTURE(c.curve_depth);
            std::vector<Vector2> spine = iconSpine(c.node_count, L, c.curve_depth);
            REQUIRE(spine.size() == (size_t)c.node_count);
            float segment = L / (c.node_count - 1);
            for (int i = 1; i < c.node_count; ++i)
                CHECK(std::abs(dist(spine[i - 1], spine[i]) - segment) <=
                      spineTolerance());
        }
    }

    TEST_CASE("node i and node n - 1 - i reflect through the midpoint") {
        for (SpineCase c : SPINE_CASES) {
            CAPTURE(c.node_count);
            CAPTURE(c.curve_depth);
            std::vector<Vector2> spine = iconSpine(c.node_count, L, c.curve_depth);
            REQUIRE(spine.size() == (size_t)c.node_count);
            Vector2 centre = midpoint(spine.front(), spine.back());
            for (int i = 0; i < c.node_count; ++i) {
                Vector2 mirror = spine[c.node_count - 1 - i];
                Vector2 reflected = {2 * centre.x - spine[i].x,
                                     2 * centre.y - spine[i].y};
                CHECK(dist(mirror, reflected) <= spineTolerance());
            }
        }
    }

    TEST_CASE("a curved spine bends away from its chord") {
        for (SpineCase c : SPINE_CASES) {
            CAPTURE(c.node_count);
            CAPTURE(c.curve_depth);
            std::vector<Vector2> spine = iconSpine(c.node_count, L, c.curve_depth);
            REQUIRE(spine.size() == (size_t)c.node_count);
            float farthest = 0.0f;
            for (Vector2 p : spine)
                farthest = std::max(
                    farthest, distanceToLine(p, spine.front(), spine.back()));
            CHECK(farthest > 100 * spineTolerance());
        }
    }

    TEST_CASE("at depth zero the spine is a straight line of length L") {
        for (int n : NODE_COUNTS) {
            CAPTURE(n);
            std::vector<Vector2> spine = iconSpine(n, L, 0.0f);
            REQUIRE(spine.size() == (size_t)n);
            CHECK(std::abs(dist(spine.front(), spine.back()) - L) <=
                  spineTolerance());
            for (Vector2 p : spine)
                CHECK(distanceToLine(p, spine.front(), spine.back()) <=
                      spineTolerance());
        }
    }
}

namespace {

struct PlacementCase {
    float side;   // [px]
    float margin; // [px]
};

constexpr std::array<PlacementCase, 2> PLACEMENT_CASES = {
    {{1024.0f, 100.0f}, {32.0f, 2.0f}}};

std::vector<Vector2> allShapePoints(const BodyShape &shape) {
    std::vector<Vector2> points = shape.left;
    points.insert(points.end(), shape.right.begin(), shape.right.end());
    for (const auto &part : shape.rigid_parts)
        points.insert(points.end(), part.begin(), part.end());
    for (const auto &eye : shape.eye_bumps)
        points.insert(points.end(), eye.begin(), eye.end());
    for (const SpineStrip &fin : shape.dorsal_fins) {
        points.insert(points.end(), fin.left.begin(), fin.left.end());
        points.insert(points.end(), fin.right.begin(), fin.right.end());
    }
    return points;
}

struct Box {
    Vector2 min;
    Vector2 max;
};

Box placedBox(const BodyShape &shape, IconPlacement placement) {
    auto toPixels = [&](Vector2 p) {
        return Vector2{p.x * placement.scale + placement.offset.x,
                       p.y * placement.scale + placement.offset.y};
    };
    std::vector<Vector2> points = allShapePoints(shape);
    Box box = {toPixels(points[0]), toPixels(points[0])};
    for (Vector2 p : points) {
        Vector2 px = toPixels(p);
        box.min = {std::min(box.min.x, px.x), std::min(box.min.y, px.y)};
        box.max = {std::max(box.max.x, px.x), std::max(box.max.y, px.y)};
    }
    return box;
}

void forEachPlacedShark(auto check) {
    for (SpineCase s : SPINE_CASES)
        for (PlacementCase p : PLACEMENT_CASES) {
            CAPTURE(s.node_count);
            CAPTURE(s.curve_depth);
            CAPTURE(p.side);
            CAPTURE(p.margin);
            BodyShape shape =
                buildBodyShape(iconSpine(s.node_count, L, s.curve_depth), L);
            check(placedBox(shape, fitToIcon(shape, p.side, p.margin)), p);
        }
}

float pixelTolerance(float side) { return 1e-5f * side; }

} // namespace

TEST_SUITE("icon placement") {
    TEST_CASE("the whole shape lies inside the square inset by the margin") {
        forEachPlacedShark([](Box box, PlacementCase p) {
            float tolerance = pixelTolerance(p.side);
            CHECK(box.min.x >= p.margin - tolerance);
            CHECK(box.min.y >= p.margin - tolerance);
            CHECK(box.max.x <= p.side - p.margin + tolerance);
            CHECK(box.max.y <= p.side - p.margin + tolerance);
        });
    }

    TEST_CASE("the shape's bounding box is centred in the square") {
        forEachPlacedShark([](Box box, PlacementCase p) {
            CHECK(std::abs((box.min.x + box.max.x) / 2 - p.side / 2) <=
                  1e-3f * p.side);
            CHECK(std::abs((box.min.y + box.max.y) / 2 - p.side / 2) <=
                  1e-3f * p.side);
        });
    }

    TEST_CASE("the shape's longer extent fills the inset square") {
        forEachPlacedShark([](Box box, PlacementCase p) {
            float longer = std::max(box.max.x - box.min.x, box.max.y - box.min.y);
            CHECK(std::abs(longer - (p.side - 2 * p.margin)) <=
                  pixelTolerance(p.side));
        });
    }
}

namespace {

std::vector<Vector2> rotatedSpine(std::vector<Vector2> spine, float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    for (Vector2 &p : spine)
        p = {c * p.x - s * p.y, s * p.x + c * p.y};
    return spine;
}

constexpr std::array<float, 3> REVIEW_ROTATIONS = {0.7f, 2.5f, -1.2f}; // [rad]

} // namespace

TEST_SUITE("icon review") {
    TEST_CASE("the spine's chord runs from the nose along +x") {
        for (SpineCase c : SPINE_CASES) {
            CAPTURE(c.node_count);
            CAPTURE(c.curve_depth);
            std::vector<Vector2> spine = iconSpine(c.node_count, L, c.curve_depth);
            CHECK(dist(spine.front(), Vector2{0, 0}) <= spineTolerance());
            CHECK(std::abs(spine.back().y) <= spineTolerance());
            CHECK(spine.back().x > 0);
        }
    }

    TEST_CASE("a rotated shark is fitted, centred and inside the margin") {
        for (SpineCase s : SPINE_CASES)
            for (PlacementCase p : PLACEMENT_CASES)
                for (float angle : REVIEW_ROTATIONS) {
                    CAPTURE(s.node_count);
                    CAPTURE(s.curve_depth);
                    CAPTURE(p.side);
                    CAPTURE(angle);
                    BodyShape shape = buildBodyShape(
                        rotatedSpine(iconSpine(s.node_count, L, s.curve_depth),
                                     angle),
                        L);
                    Box box = placedBox(shape, fitToIcon(shape, p.side, p.margin));
                    float tolerance = pixelTolerance(p.side);
                    CHECK(box.min.x >= p.margin - tolerance);
                    CHECK(box.min.y >= p.margin - tolerance);
                    CHECK(box.max.x <= p.side - p.margin + tolerance);
                    CHECK(box.max.y <= p.side - p.margin + tolerance);
                    CHECK(std::abs((box.min.x + box.max.x) / 2 - p.side / 2) <=
                          1e-3f * p.side);
                    CHECK(std::abs((box.min.y + box.max.y) / 2 - p.side / 2) <=
                          1e-3f * p.side);
                }
    }
}
