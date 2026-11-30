#include "doctest/doctest.h"

#include "simulation.h"
#include "raymath.h"
#include "test_support.h"
#include <cmath>
#include <vector>

namespace {

constexpr World STEER_WORLD = {20.0f, 12.0f};
constexpr float STEER_CELL_SIZE = 1.0f;

constexpr MotionParams FISH = {.v_min = 0.3f,
                               .v_cruise = 0.7f,
                               .v_max = 1.4f,
                               .r_max = 5.0f,
                               .T_v = 0.1f,
                               .T_r = 0.1f,
                               .K_phi = 4.0f,
                               .tau = 0.25f,
                               .wall_clearance = 0.0f};

constexpr FishSteeringParams WEIGHTED = {.sight_range = 1.0f,
                                         .comfort_range = 0.4f,
                                         .flee_range = 3.0f,
                                         .escape_range = 2.0f,
                                         .break_angle = 0.9f,
                                         .wall_buffer_dist = 2.5f,
                                         .w_walls = 4.0f,
                                         .w_separation = 2.0f,
                                         .w_coherence = 1.5f,
                                         .w_flee = 3.5f,
                                         .T_align = 0.4f,
                                         .T_cruise = 0.6f};

FishSteeringParams unweighted() {
    FishSteeringParams p = WEIGHTED;
    p.w_walls = 0.0f;
    p.w_separation = 0.0f;
    p.w_coherence = 0.0f;
    p.w_flee = 0.0f;
    return p;
}

FishSteeringParams only(float FishSteeringParams::*weight) {
    FishSteeringParams p = unweighted();
    p.*weight = WEIGHTED.*weight;
    return p;
}

Fish fishAt(Vector2 pos, float phi = 0.0f, float v = FISH.v_cruise,
            bool dead = false) {
    Fish f{};
    f.kin = kinAt(pos, phi, v);
    f.dead = dead;
    return f;
}

Shark sharkAt(Vector2 nose, Vector2 heading) {
    Shark s{};
    s.kin = kinAt(nose, std::atan2(-heading.y, heading.x), 1.0f);
    s.kin.heading = heading;
    s.body = seedSharkBody(s.kin, bodyParams(0.1f));
    return s;
}

Vector2 steer(const std::vector<Fish> &fish, const std::vector<Shark> &sharks,
              const FishSteeringParams &params,
              const MotionParams &motion = FISH) {
    Grid grid(STEER_WORLD, STEER_CELL_SIZE);
    grid.build(fish);
    return desiredFishAcceleration(0, sharks, fish, motion, grid, params,
                                   STEER_WORLD);
}

Vector2 steerAlone(Vector2 pos, const FishSteeringParams &params,
                   const MotionParams &motion = FISH) {
    return steer({fishAt(pos)}, {}, params, motion);
}

void checkVector(Vector2 actual, Vector2 expected, float tolerance = 1e-5f) {
    CHECK(std::abs(actual.x - expected.x) <= tolerance * (1.0f + std::abs(expected.x)));
    CHECK(std::abs(actual.y - expected.y) <= tolerance * (1.0f + std::abs(expected.y)));
}

MotionParams withWallClearance(float clearance) {
    MotionParams m = FISH;
    m.wall_clearance = clearance;
    return m;
}

} // namespace

TEST_CASE("R12: wall repulsion is zero farther than the buffer plus the wall "
          "clearance from every wall") {
    FishSteeringParams p = only(&FishSteeringParams::w_walls);
    for (float clearance : {0.0f, 0.5f}) {
        float inner = p.wall_buffer_dist + clearance + 0.01f;
        for (Vector2 pos : {Vector2{inner, inner},
                            Vector2{STEER_WORLD.width - inner, inner},
                            Vector2{inner, STEER_WORLD.height - inner},
                            Vector2{STEER_WORLD.width - inner,
                                    STEER_WORLD.height - inner},
                            Vector2{STEER_WORLD.width / 2,
                                    STEER_WORLD.height / 2}}) {
            CAPTURE(clearance);
            CAPTURE(pos.x);
            CAPTURE(pos.y);
            Vector2 a = steerAlone(pos, p, withWallClearance(clearance));
            CHECK(a.x == 0.0f);
            CHECK(a.y == 0.0f);
        }
    }
}

TEST_CASE("R12: wall repulsion points away from the nearer wall and rises "
          "linearly from 0 at the buffer to W_WALLS at the wall clearance") {
    FishSteeringParams p = only(&FishSteeringParams::w_walls);
    float buffer = p.wall_buffer_dist;
    float mid_x = STEER_WORLD.width / 2;
    float mid_y = STEER_WORLD.height / 2;
    for (float clearance : {0.0f, 0.5f}) {
        MotionParams m = withWallClearance(clearance);
        for (float fraction : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) {
            float d = fraction * buffer;
            float size = p.w_walls * (1.0f - fraction);
            CAPTURE(clearance);
            CAPTURE(fraction);
            checkVector(steerAlone({clearance + d, mid_y}, p, m), {size, 0});
            checkVector(
                steerAlone({STEER_WORLD.width - clearance - d, mid_y}, p, m),
                {-size, 0});
            checkVector(steerAlone({mid_x, clearance + d}, p, m), {0, size});
            checkVector(
                steerAlone({mid_x, STEER_WORLD.height - clearance - d}, p, m),
                {0, -size});
        }
    }
}

TEST_CASE("R12: in a corner each axis points away from its nearer wall") {
    FishSteeringParams p = only(&FishSteeringParams::w_walls);
    float dx = 0.3f * p.wall_buffer_dist;
    float dy = 0.6f * p.wall_buffer_dist;
    float ax = p.w_walls * 0.7f;
    float ay = p.w_walls * 0.4f;
    checkVector(steerAlone({dx, dy}, p), {ax, ay});
    checkVector(steerAlone({STEER_WORLD.width - dx, dy}, p), {-ax, ay});
    checkVector(steerAlone({dx, STEER_WORLD.height - dy}, p), {ax, -ay});
    checkVector(
        steerAlone({STEER_WORLD.width - dx, STEER_WORLD.height - dy}, p),
        {-ax, -ay});
}

namespace {

const Vector2 NOSE = {10.0f, 6.0f};
const Vector2 EAST = {1.0f, 0.0f};

Vector2 flee(Vector2 fish_pos, const Shark &shark,
             const MotionParams &motion = FISH) {
    return steer({fishAt(fish_pos)}, {shark},
                 only(&FishSteeringParams::w_flee), motion);
}

float angleBetween(Vector2 a, Vector2 b) {
    return std::abs(std::atan2(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y));
}

} // namespace

TEST_CASE("R13: a fish behind the shark flees at W_FLEE away from the "
          "nearest point on the body line") {
    float w = WEIGHTED.w_flee;
    float tail_x = NOSE.x - L;
    Shark shark = sharkAt(NOSE, EAST);
    struct Case {
        Vector2 fish;
        Vector2 away;
    };
    float r = 1.0f / std::sqrt(2.0f);
    for (Case c : {Case{{NOSE.x, NOSE.y - 1.0f}, {0, -1}},
                   Case{{NOSE.x, NOSE.y + 2.5f}, {0, 1}},
                   Case{{NOSE.x - 1.5f, NOSE.y + 0.5f}, {0, 1}},
                   Case{{NOSE.x - 1.5f, NOSE.y - 2.9f}, {0, -1}},
                   Case{{tail_x - 1.0f, NOSE.y}, {-1, 0}},
                   Case{{tail_x - 2.0f, NOSE.y + 2.0f}, {-r, r}},
                   Case{{tail_x - 0.5f, NOSE.y - 0.5f}, {-r, -r}}}) {
        CAPTURE(c.fish.x);
        CAPTURE(c.fish.y);
        Vector2 a = flee(c.fish, shark);
        CHECK(Vector2Length(a) == doctest::Approx(w).epsilon(1e-4));
        checkVector(a, c.away * w, 1e-4f);
    }
}

TEST_CASE("R13: the flee is the same size for any shark heading") {
    float w = WEIGHTED.w_flee;
    Vector2 centre = {STEER_WORLD.width / 2, STEER_WORLD.height / 2};
    for (float phi = 0.0f; phi < 2 * PI; phi += 0.4f) {
        Vector2 heading = {std::cos(phi), -std::sin(phi)};
        Vector2 left = {heading.y, -heading.x};
        Shark shark = sharkAt(centre, heading);
        Vector2 beside = centre - heading * (0.5f * L) + left * 1.2f;
        CAPTURE(phi);
        Vector2 a = flee(beside, shark);
        CHECK(Vector2Length(a) == doctest::Approx(w).epsilon(1e-4));
        checkVector(a, left * w, 1e-4f);
    }
}

TEST_CASE("R13: no flee without a body line within the flee range") {
    float range = WEIGHTED.flee_range;
    Shark shark = sharkAt(NOSE, EAST);
    for (Vector2 fish : {Vector2{NOSE.x - L - range * 1.01f, NOSE.y},
                         Vector2{NOSE.x - 1.0f, NOSE.y + range * 1.01f},
                         Vector2{NOSE.x + range * 1.01f, NOSE.y}}) {
        CAPTURE(fish.x);
        CAPTURE(fish.y);
        Vector2 a = flee(fish, shark);
        CHECK(a.x == 0.0f);
        CHECK(a.y == 0.0f);
    }
    Vector2 a = steer({fishAt(NOSE + Vector2{0, 1})}, {},
                      only(&FishSteeringParams::w_flee));
    CHECK(a.x == 0.0f);
    CHECK(a.y == 0.0f);
}

namespace {

constexpr float ESCAPE_PHI = 0.7f;

struct EscapeScene {
    Vector2 heading = {std::cos(ESCAPE_PHI), -std::sin(ESCAPE_PHI)};
    Vector2 left = {heading.y, -heading.x};
    Shark shark = sharkAt(NOSE, heading);

    Vector2 bearing(float theta) const {
        return heading * std::cos(theta) + left * std::sin(theta);
    }
    Vector2 fishAhead(float theta, float distance) const {
        return NOSE + bearing(theta) * distance;
    }
    Vector2 breakDirection(float side) const {
        float beta = WEIGHTED.break_angle;
        return heading * std::cos(beta) + left * (side * std::sin(beta));
    }
    Vector2 mirror(Vector2 v) const {
        return heading * (2 * Vector2DotProduct(v, heading)) - v;
    }
};

float cross2(Vector2 a, Vector2 b) { return a.x * b.y - a.y * b.x; }

} // namespace

TEST_CASE("R14: at or beyond the escape range a fish ahead flees straight away "
          "from the body line") {
    EscapeScene scene;
    float escape = WEIGHTED.escape_range;
    for (float theta : {0.0f, 0.3f, -0.3f, 1.0f, -1.0f, 1.5f, -1.5f})
        for (float d : {escape, 1.2f * escape, 0.95f * WEIGHTED.flee_range}) {
            CAPTURE(theta);
            CAPTURE(d);
            Vector2 a = flee(scene.fishAhead(theta, d), scene.shark);
            CHECK(angleBetween(a, scene.bearing(theta)) < 1e-3f);
        }
}

TEST_CASE("R14: within the escape range the flee turns from the away direction "
          "toward the break direction on the fish's side") {
    EscapeScene scene;
    float escape = WEIGHTED.escape_range;
    for (float theta : {0.3f, 0.6f, 1.3f, 1.5f})
        for (float side : {1.0f, -1.0f})
            for (float fraction : {0.1f, 0.4f, 0.75f, 0.95f}) {
                float bearing = side * theta;
                CAPTURE(bearing);
                CAPTURE(fraction);
                Vector2 away = scene.bearing(bearing);
                Vector2 brk = scene.breakDirection(side);
                Vector2 a = flee(scene.fishAhead(bearing, fraction * escape),
                                 scene.shark);
                float det = cross2(away, brk);
                float toward_away = cross2(a, brk) / det;
                float toward_break = cross2(away, a) / det;
                CHECK(toward_away >= 0.0f);
                CHECK(toward_break > 0.0f);
            }
}

TEST_CASE("R14: a closer fish on the same bearing is turned at least as far") {
    EscapeScene scene;
    float escape = WEIGHTED.escape_range;
    for (float bearing : {0.3f, -0.6f, 1.2f, -1.5f}) {
        Vector2 away = scene.bearing(bearing);
        float previous_turn = 0.0f;
        for (float d = escape; d > 0.05f; d -= 0.05f) {
            CAPTURE(bearing);
            CAPTURE(d);
            float turn =
                angleBetween(flee(scene.fishAhead(bearing, d), scene.shark),
                             away);
            CHECK(turn >= previous_turn - 1e-5f);
            previous_turn = turn;
        }
        CHECK(previous_turn > 0.0f);
    }
}

TEST_CASE("R14: mirroring the fish across the shark's path mirrors the flee") {
    EscapeScene scene;
    for (float theta : {0.2f, 0.7f, 1.2f, 2.0f, 2.8f})
        for (float d : {0.3f, 1.0f, 1.8f, 2.6f}) {
            CAPTURE(theta);
            CAPTURE(d);
            Vector2 offset = scene.bearing(theta) * d;
            Vector2 a = flee(NOSE + offset, scene.shark);
            Vector2 mirrored = flee(NOSE + scene.mirror(offset), scene.shark);
            checkVector(mirrored, scene.mirror(a), 1e-4f);
        }
}

namespace {

enum class Wall { Left, Right, Top, Bottom };

constexpr Wall ALL_WALLS[] = {Wall::Left, Wall::Right, Wall::Top, Wall::Bottom};

// Wall frame: u is the distance from the wall, v runs along it.
Vector2 wallPoint(Wall wall, float u, float v) {
    switch (wall) {
    case Wall::Left:
        return {u, v};
    case Wall::Right:
        return {STEER_WORLD.width - u, v};
    case Wall::Top:
        return {v, u};
    case Wall::Bottom:
        return {v, STEER_WORLD.height - u};
    }
    return {};
}

Vector2 wallVector(Wall wall, float du, float dv) {
    return wallPoint(wall, du, dv) - wallPoint(wall, 0, 0);
}

constexpr float ALONG_WALL = 6.0f;

Vector2 fleeIntoAndAlongWall(Wall wall, float u, const MotionParams &motion) {
    Shark shark = sharkAt(wallPoint(wall, u + 1.0f, ALONG_WALL + 1.0f + L),
                          wallVector(wall, 0, 1));
    return flee(wallPoint(wall, u, ALONG_WALL), shark, motion);
}

Vector2 fleeStraightIntoWall(Wall wall, float u, const MotionParams &motion) {
    Shark shark = sharkAt(wallPoint(wall, u + 1.0f, ALONG_WALL + 1.0f),
                          wallVector(wall, 0, 1));
    return flee(wallPoint(wall, u, ALONG_WALL), shark, motion);
}

float shareIntoWall(Wall wall, Vector2 a) {
    return -Vector2DotProduct(a, wallVector(wall, 1, 0)) / Vector2Length(a);
}

} // namespace

TEST_CASE("R15: within the wall buffer the flee has a smaller share into the "
          "wall than outside it") {
    float buffer = WEIGHTED.wall_buffer_dist;
    for (float clearance : {0.0f, 0.5f})
        for (Wall wall : ALL_WALLS) {
            MotionParams m = withWallClearance(clearance);
            float outside =
                shareIntoWall(wall, fleeIntoAndAlongWall(wall, clearance + buffer + 2.0f, m));
            CHECK(outside > 0.0f);
            for (float fraction : {0.0f, 0.2f, 0.5f, 0.8f}) {
                CAPTURE(clearance);
                CAPTURE(static_cast<int>(wall));
                CAPTURE(fraction);
                float inside = shareIntoWall(
                    wall, fleeIntoAndAlongWall(wall, clearance + fraction * buffer, m));
                CHECK(inside < outside);
            }
        }
}

TEST_CASE("R15: at the wall clearance the flee has no component into the wall "
          "and keeps the size W_FLEE") {
    for (float clearance : {0.0f, 0.5f})
        for (Wall wall : ALL_WALLS) {
            CAPTURE(clearance);
            CAPTURE(static_cast<int>(wall));
            Vector2 a = fleeIntoAndAlongWall(wall, clearance, withWallClearance(clearance));
            CHECK(shareIntoWall(wall, a) <= 1e-6f);
            CHECK(Vector2Length(a) ==
                  doctest::Approx(WEIGHTED.w_flee).epsilon(1e-4));
        }
}

TEST_CASE("R15: within the wall buffer a flee with a component left keeps the "
          "size W_FLEE") {
    float buffer = WEIGHTED.wall_buffer_dist;
    for (float clearance : {0.0f, 0.5f})
        for (Wall wall : ALL_WALLS)
            for (float fraction : {0.1f, 0.4f, 0.7f, 0.95f}) {
                CAPTURE(clearance);
                CAPTURE(static_cast<int>(wall));
                CAPTURE(fraction);
                MotionParams m = withWallClearance(clearance);
                float u = clearance + fraction * buffer;
                for (Vector2 a : {fleeIntoAndAlongWall(wall, u, m), fleeStraightIntoWall(wall, u, m)})
                    CHECK(Vector2Length(a) ==
                          doctest::Approx(WEIGHTED.w_flee).epsilon(1e-4));
            }
}

TEST_CASE("R15: a flee pushed straight into a wall at the wall clearance is "
          "zero") {
    for (float clearance : {0.0f, 0.5f})
        for (Wall wall : ALL_WALLS) {
            CAPTURE(clearance);
            CAPTURE(static_cast<int>(wall));
            Vector2 a =
                fleeStraightIntoWall(wall, clearance, withWallClearance(clearance));
            CHECK(Vector2Length(a) <= 1e-6f);
        }
}

namespace {

const Vector2 SCHOOL_CENTRE = {STEER_WORLD.width / 2, STEER_WORLD.height / 2};
constexpr float SCHOOL_PHI = 0.3f;

Vector2 unitAt(float angle) { return {std::cos(angle), -std::sin(angle)}; }

Fish schoolFish(Vector2 offset, float phi = SCHOOL_PHI,
                float v = FISH.v_cruise, bool dead = false) {
    return fishAt(SCHOOL_CENTRE + offset, phi, v, dead);
}

Vector2 velocity(const Fish &f) { return f.kin.heading * f.kin.v; }

} // namespace

TEST_CASE("R16: separation points away from a neighbour within the comfort "
          "range") {
    FishSteeringParams p = only(&FishSteeringParams::w_separation);
    for (float angle : {0.0f, 1.0f, 2.5f, 4.0f})
        for (float fraction : {0.25f, 0.5f, 0.9f}) {
            CAPTURE(angle);
            CAPTURE(fraction);
            Vector2 rel = unitAt(angle) * (fraction * p.comfort_range);
            Vector2 a = steer({schoolFish({}), schoolFish(rel)}, {}, p);
            CHECK(Vector2DotProduct(a, rel) < 0.0f);
            CHECK(std::abs(cross2(a, rel)) <=
                  1e-5f * Vector2Length(a) * Vector2Length(rel));
        }
}

TEST_CASE("R16: separation points away from each of two neighbours") {
    FishSteeringParams p = only(&FishSteeringParams::w_separation);
    Vector2 rel1 = unitAt(0.2f) * (0.3f * p.comfort_range);
    Vector2 rel2 = unitAt(1.9f) * (0.7f * p.comfort_range);
    Vector2 a =
        steer({schoolFish({}), schoolFish(rel1), schoolFish(rel2)}, {}, p);
    float det = cross2(rel1, rel2);
    float away_from_1 = -cross2(a, rel2) / det;
    float away_from_2 = -cross2(rel1, a) / det;
    CHECK(away_from_1 > 0.0f);
    CHECK(away_from_2 > 0.0f);
}

TEST_CASE("R16: separation is zero beyond the comfort range") {
    FishSteeringParams p = only(&FishSteeringParams::w_separation);
    for (float d : {1.01f * p.comfort_range,
                    0.5f * (p.comfort_range + p.sight_range),
                    0.99f * p.sight_range}) {
        CAPTURE(d);
        Vector2 a =
            steer({schoolFish({}), schoolFish(unitAt(0.8f) * d)}, {}, p);
        CHECK(Vector2Length(a) <= 1e-5f * p.w_separation);
    }
}

TEST_CASE("R16: cohesion is W_COHERENCE times the mean relative position of "
          "the neighbours within sight range") {
    FishSteeringParams p = only(&FishSteeringParams::w_coherence);
    float sight = p.sight_range;
    std::vector<Vector2> near = {unitAt(0.1f) * (0.2f * sight),
                                 unitAt(2.0f) * (0.6f * sight),
                                 unitAt(3.5f) * (0.95f * sight),
                                 unitAt(5.0f) * (0.45f * sight)};
    std::vector<Fish> fish = {schoolFish({})};
    Vector2 sum{};
    for (Vector2 rel : near) {
        fish.push_back(schoolFish(rel));
        sum += rel;
    }
    fish.push_back(schoolFish(unitAt(1.0f) * (1.05f * sight)));
    checkVector(steer(fish, {}, p), sum * (p.w_coherence / near.size()));
}

TEST_CASE("R16: alignment is the mean neighbour velocity minus the own "
          "velocity over T_ALIGN") {
    FishSteeringParams p = unweighted();
    std::vector<Fish> fish = {
        schoolFish({}), schoolFish({0.2f, 0.1f}, 1.4f, 0.5f),
        schoolFish({-0.3f, 0.2f}, -0.8f, 1.1f),
        schoolFish({0.1f, -0.5f}, 3.0f, 0.9f)};
    Vector2 mean = (velocity(fish[1]) + velocity(fish[2]) + velocity(fish[3])) /
                   3.0f;
    checkVector(steer(fish, {}, p), (mean - velocity(fish[0])) / p.T_align);
}

TEST_CASE("R16: cruise is heading times (v_cruise - v) over T_CRUISE") {
    FishSteeringParams p = unweighted();
    for (float v : {FISH.v_min, 0.5f * FISH.v_cruise, 1.5f * FISH.v_cruise,
                    FISH.v_max}) {
        CAPTURE(v);
        Fish f = schoolFish({}, SCHOOL_PHI, v);
        checkVector(steer({f}, {}, p),
                    f.kin.heading * ((FISH.v_cruise - v) / p.T_cruise));
    }
}

TEST_CASE("R16: dead fish, the fish itself and fish beyond the sight range "
          "are never neighbours") {
    FishSteeringParams p = only(&FishSteeringParams::w_coherence);
    float sight = p.sight_range;
    Fish self = schoolFish({});
    Fish live = schoolFish(unitAt(0.4f) * (0.6f * sight), 1.5f, 1.0f);
    Fish dead = schoolFish(unitAt(2.4f) * (0.5f * p.comfort_range), -1.0f,
                           0.4f, true);
    Fish far = schoolFish(unitAt(4.0f) * (1.05f * sight), 2.0f, 1.2f);
    Vector2 rel = live.kin.pos - self.kin.pos;
    Vector2 expected = rel * p.w_coherence +
                       (velocity(live) - velocity(self)) / p.T_align;
    checkVector(steer({self, live, dead, far}, {}, p), expected);
    checkVector(steer({self, dead, far, live}, {}, p), expected);

    FishSteeringParams sep = only(&FishSteeringParams::w_separation);
    Vector2 a = steer({schoolFish({}), dead}, {}, sep);
    CHECK(a.x == 0.0f);
    CHECK(a.y == 0.0f);
}
