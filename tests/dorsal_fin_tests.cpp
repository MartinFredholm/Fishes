#include "doctest/doctest.h"

#include "test_support.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

struct KnownPath {
    std::vector<Vector2> nodes;
    Vector2 nose{};
    Vector2 fwd{};
    Vector2 centre{};
    float radius = 0.0f;
    float bend = 0.0f;

    float offPath(Vector2 p) const {
        if (radius == 0.0f)
            return std::abs(fwd.x * (p.y - nose.y) - fwd.y * (p.x - nose.x));
        return std::abs(dist(p, centre) - radius);
    }
    Vector2 tailward(Vector2 p) const {
        if (radius == 0.0f)
            return {-fwd.x, -fwd.y};
        float n = dist(p, centre);
        Vector2 u = {(p.x - centre.x) / n, (p.y - centre.y) / n};
        return {-bend * u.y, bend * u.x};
    }
    Vector2 left(Vector2 p) const {
        Vector2 t = tailward(p);
        return {-t.y, t.x};
    }
};

KnownPath straightPath(Vector2 nose, Vector2 fwd) {
    KnownPath k;
    k.nodes = straightSpine(nose, fwd);
    k.nose = nose;
    k.fwd = fwd;
    return k;
}

KnownPath arcPath(Vector2 centre, float radius, float bend) {
    KnownPath k;
    k.nodes = arcSpine(centre, radius, bend);
    k.centre = centre;
    k.radius = radius;
    k.bend = bend;
    return k;
}

std::vector<KnownPath> testPaths() {
    std::vector<KnownPath> paths = {straightPath({12.0f, 7.0f}, {0.6f, -0.8f}),
                                    straightPath({5.0f, 5.0f}, {-1.0f, 0.0f})};
    for (float radius : {3.0f, 1.5f, TIGHTEST_TURN_RADIUS})
        for (float bend : {1.0f, -1.0f})
            paths.push_back(arcPath({15.0f, 8.0f}, radius, bend));
    return paths;
}

Vector2 midpoint(Vector2 a, Vector2 b) {
    return {(a.x + b.x) / 2, (a.y + b.y) / 2};
}

float dot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }

Vector2 minus(Vector2 a, Vector2 b) { return {a.x - b.x, a.y - b.y}; }

bool insideTriangle(Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
    float d1 = cross(a, b, p), d2 = cross(b, c, p), d3 = cross(c, a, p);
    return (d1 > 0 && d2 > 0 && d3 > 0) || (d1 < 0 && d2 < 0 && d3 < 0);
}

bool insideBodyOutline(Vector2 p, const BodyShape &shape) {
    for (size_t i = 0; i + 1 < shape.left.size(); ++i)
        if (insideTriangle(p, shape.right[i], shape.left[i],
                           shape.right[i + 1]) ||
            insideTriangle(p, shape.left[i], shape.right[i + 1],
                           shape.left[i + 1]))
            return true;
    return false;
}

float maxWidth(const SpineStrip &fin) {
    float widest = 0.0f;
    for (size_t i = 0; i < fin.left.size(); ++i)
        widest = std::max(widest, dist(fin.left[i], fin.right[i]));
    return widest;
}

void checkPointedAndInsideBody(const BodyShape &shape) {
    for (const SpineStrip &fin : shape.dorsal_fins) {
        REQUIRE(fin.left.size() == fin.right.size());
        REQUIRE(fin.left.size() >= 3);
        CHECK(dist(fin.left.front(), fin.right.front()) <= MM);
        CHECK(dist(fin.left.back(), fin.right.back()) <= MM);
        for (size_t i = 0; i < fin.left.size(); ++i) {
            CAPTURE(i);
            CHECK(insideBodyOutline(fin.left[i], shape));
            CHECK(insideBodyOutline(fin.right[i], shape));
        }
    }
}

} // namespace

TEST_SUITE("dorsal fins") {

TEST_CASE("there are two dorsal fins") {
    BodyShape shape = buildBodyShape(straightSpine({5.0f, 5.0f}, {1.0f, 0.0f}), L);
    CHECK(shape.dorsal_fins.size() == 2);
}

TEST_CASE("a dorsal fin's centre line follows the spine, straight or bent") {
    for (const KnownPath &path : testPaths()) {
        CAPTURE(path.radius);
        CAPTURE(path.bend);
        BodyShape shape = buildBodyShape(path.nodes, L);
        for (const SpineStrip &fin : shape.dorsal_fins)
            for (size_t i = 0; i < fin.left.size(); ++i) {
                CAPTURE(i);
                CHECK(path.offPath(midpoint(fin.left[i], fin.right[i])) <= MM);
            }
    }
}

TEST_CASE("a dorsal fin is symmetric across the spine with left on the left") {
    for (const KnownPath &path : testPaths()) {
        CAPTURE(path.radius);
        CAPTURE(path.bend);
        BodyShape shape = buildBodyShape(path.nodes, L);
        for (const SpineStrip &fin : shape.dorsal_fins)
            for (size_t i = 0; i < fin.left.size(); ++i) {
                CAPTURE(i);
                Vector2 mid = midpoint(fin.left[i], fin.right[i]);
                Vector2 across = minus(fin.left[i], fin.right[i]);
                CHECK(std::abs(dot(across, path.tailward(mid))) <= MM);
                CHECK(dot(across, path.left(mid)) >= -MM);
            }
    }
}

TEST_CASE("a dorsal fin runs from its leading edge back toward the tail") {
    for (const KnownPath &path : testPaths()) {
        CAPTURE(path.radius);
        CAPTURE(path.bend);
        BodyShape shape = buildBodyShape(path.nodes, L);
        for (const SpineStrip &fin : shape.dorsal_fins)
            for (size_t i = 0; i + 1 < fin.left.size(); ++i) {
                CAPTURE(i);
                Vector2 mid = midpoint(fin.left[i], fin.right[i]);
                Vector2 next = midpoint(fin.left[i + 1], fin.right[i + 1]);
                CHECK(dot(minus(next, mid), path.tailward(mid)) > 0.0f);
            }
    }
}

TEST_CASE("a dorsal fin is pointed at both ends and lies inside the body") {
    for (const KnownPath &path : testPaths()) {
        CAPTURE(path.radius);
        CAPTURE(path.bend);
        checkPointedAndInsideBody(buildBodyShape(path.nodes, L));
    }
}

TEST_CASE("dorsal fins stay pointed and inside the body while swimming and "
          "turning") {
    const BodyParams params = bodyParams(0.1f);
    const float dt = 1.0f / 60.0f;
    for (float r : {0.0f, 0.8f, -0.8f}) {
        CAPTURE(r);
        Kinematics kin = kinAt({15.0f, 8.0f}, 0.3f, 1.0f, r);
        SharkBody body = seedSharkBody(kin, params);
        for (int f = 0; f < 300; ++f) {
            kin = turnStep(kin, r, dt);
            body = updateSharkBody(body, kin, params, dt);
            if (f % 7 == 0)
                checkPointedAndInsideBody(buildBodyShape(body.spine, L));
        }
    }
}

TEST_CASE("the first dorsal fin is ahead of the second and larger") {
    Vector2 nose = {5.0f, 5.0f}, fwd = {1.0f, 0.0f};
    BodyShape shape = buildBodyShape(straightSpine(nose, fwd), L);
    REQUIRE(shape.dorsal_fins.size() == 2);
    const SpineStrip &first = shape.dorsal_fins[0];
    const SpineStrip &second = shape.dorsal_fins[1];
    auto ahead = [&](Vector2 p) { return dot(minus(p, nose), fwd); };
    CHECK(ahead(first.left.back()) > ahead(second.left.front()));
    CHECK(dist(first.left.front(), first.left.back()) >
          dist(second.left.front(), second.left.back()));
    CHECK(maxWidth(first) > maxWidth(second));
}

}
