#include "doctest/doctest.h"

#include "simulation.h"
#include "raymath.h"
#include "test_support.h"
#include <cmath>
#include <vector>

namespace {

constexpr World STEER_WORLD = {30.0f, 20.0f};
constexpr Vector2 MIDDLE = {STEER_WORLD.width / 2, STEER_WORLD.height / 2};

constexpr SharkSteeringParams WEIGHTED = {.sight_range = 7.0f,
                                          .comfort_range = 2.5f,
                                          .wall_buffer_dist = 2.0f,
                                          .wall_fade_angle = 0.3f,
                                          .w_walls = 4.5f,
                                          .w_separation = 3.5f,
                                          .w_chase = 2.5f,
                                          .T_cruise = 0.7f};

SharkSteeringParams unweighted() {
    SharkSteeringParams p = WEIGHTED;
    p.w_walls = 0.0f;
    p.w_separation = 0.0f;
    p.w_chase = 0.0f;
    return p;
}

SharkSteeringParams only(float SharkSteeringParams::*weight) {
    SharkSteeringParams p = unweighted();
    p.*weight = WEIGHTED.*weight;
    return p;
}

Vector2 unitAt(float angle) { return {std::cos(angle), -std::sin(angle)}; }

Shark sharkAt(Vector2 nose, float phi, float hunger = 0.0f) {
    Shark s{};
    s.kin = kinAt(nose, phi, SHARK_PARAMS.v_cruise);
    s.body = seedSharkBody(s.kin, bodyParams(0.1f));
    s.hunger = {hunger, 0.0f};
    return s;
}

Vector2 steer(const std::vector<Shark> &sharks,
              const SharkSteeringParams &params,
              const MotionParams &motion = SHARK_PARAMS) {
    return desiredSharkAcceleration(0, sharks, motion, params, STEER_WORLD);
}

Vector2 nearestOnStraightBody(Vector2 p, const Shark &s) {
    Vector2 tail = s.kin.pos - s.kin.heading * L;
    float t = Clamp(Vector2DotProduct(p - s.kin.pos, tail - s.kin.pos) / (L * L),
                    0.0f, 1.0f);
    return s.kin.pos + (tail - s.kin.pos) * t;
}

float cross2(Vector2 a, Vector2 b) { return a.x * b.y - a.y * b.x; }

void checkPointsAlong(Vector2 a, Vector2 direction) {
    float size = Vector2Length(a);
    REQUIRE(size > 0.0f);
    CHECK(Vector2DotProduct(a, direction) > 0.0f);
    CHECK(std::abs(cross2(a, direction)) <= 1e-4f * size);
}

} // namespace

TEST_CASE("shark separation points away from the nearest point on the "
          "other shark's body line, measured from the nose") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_separation);
    float comfort = p.comfort_range;
    for (float other_phi : {0.0f, 0.9f, 2.6f, -1.8f}) {
        Shark other = sharkAt(MIDDLE, other_phi);
        Vector2 fwd = other.kin.heading;
        Vector2 left = {fwd.y, -fwd.x};
        std::vector<Vector2> noses = {
            other.kin.pos - fwd * (0.4f * L) + left * (0.5f * comfort),
            other.kin.pos - fwd * (0.8f * L) - left * (0.9f * comfort),
            other.kin.pos - fwd * (L + 0.6f * comfort),
            other.kin.pos - fwd * L + unitAt(other_phi + 2.5f) * (0.7f * comfort),
            other.kin.pos + unitAt(other_phi + 0.4f) * (0.3f * comfort)};
        for (Vector2 nose : noses) {
            for (float self_phi : {0.3f, 2.0f, 4.4f}) {
                CAPTURE(other_phi);
                CAPTURE(self_phi);
                CAPTURE(nose.x);
                CAPTURE(nose.y);
                Vector2 away = nose - nearestOnStraightBody(nose, other);
                REQUIRE(Vector2Length(away) < comfort);
                checkPointsAlong(steer({sharkAt(nose, self_phi), other}, p),
                                 away);
            }
        }
    }
}

TEST_CASE("shark separation is zero when the nose is beyond the comfort "
          "range, even if the shark's own body is closer") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_separation);
    float comfort = p.comfort_range;
    for (float other_phi : {0.0f, 1.2f, -2.3f}) {
        Shark other = sharkAt(MIDDLE, other_phi);
        Vector2 fwd = other.kin.heading;
        Vector2 left = {fwd.y, -fwd.x};
        for (float beyond : {1.01f, 1.5f}) {
            CAPTURE(other_phi);
            CAPTURE(beyond);
            Vector2 beside = other.kin.pos - fwd * (0.5f * L) +
                             left * (beyond * comfort);
            CHECK(Vector2Length(steer({sharkAt(beside, other_phi), other}, p)) ==
                  0.0f);

            Vector2 behind = other.kin.pos - fwd * (L + beyond * comfort);
            Shark facing_away = sharkAt(behind, other_phi + PI);
            REQUIRE(dist(nearestOnStraightBody(other.kin.pos - fwd * L,
                                               facing_away),
                         other.kin.pos - fwd * L) < comfort);
            CHECK(Vector2Length(steer({facing_away, other}, p)) == 0.0f);
        }
    }
}

TEST_CASE("shark separation points away from each of two other sharks") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_separation);
    float comfort = p.comfort_range;
    Vector2 nose = MIDDLE;
    Shark a = sharkAt(nose + unitAt(0.3f) * (0.4f * comfort) + unitAt(0.3f) * L,
                      0.3f);
    Shark b = sharkAt(nose + unitAt(2.4f) * (0.6f * comfort), 2.4f + 1.4f);
    Vector2 away_a = nose - nearestOnStraightBody(nose, a);
    Vector2 away_b = nose - nearestOnStraightBody(nose, b);
    REQUIRE(Vector2Length(away_a) < comfort);
    REQUIRE(Vector2Length(away_b) < comfort);
    REQUIRE(std::abs(cross2(away_a, away_b)) > 0.1f * Vector2Length(away_a) *
                                                   Vector2Length(away_b));
    Vector2 acc = steer({sharkAt(nose, 1.0f), a, b}, p);
    float det = cross2(away_a, away_b);
    CHECK(cross2(acc, away_b) / det > 0.0f);
    CHECK(cross2(away_a, acc) / det > 0.0f);
}

TEST_CASE("a shark alone gets no separation") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_separation);
    for (float phi : {0.0f, 1.7f, 4.0f}) {
        CAPTURE(phi);
        CHECK(Vector2Length(steer({sharkAt(MIDDLE, phi)}, p)) == 0.0f);
    }
}

TEST_CASE("wall repulsion is zero farther than the shark wall buffer plus "
          "the wall clearance from every wall") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_walls);
    for (float clearance : {0.0f, 0.6f}) {
        MotionParams motion = SHARK_PARAMS;
        motion.wall_clearance = clearance;
        float inner = p.wall_buffer_dist + clearance + 0.01f;
        for (Vector2 pos :
             {Vector2{inner, inner}, Vector2{STEER_WORLD.width - inner, inner},
              Vector2{inner, STEER_WORLD.height - inner},
              Vector2{STEER_WORLD.width - inner, STEER_WORLD.height - inner},
              MIDDLE}) {
            CAPTURE(clearance);
            CAPTURE(pos.x);
            CAPTURE(pos.y);
            Vector2 a = steer({sharkAt(pos, 0.8f)}, p, motion);
            CHECK(a.x == 0.0f);
            CHECK(a.y == 0.0f);
        }
    }
}

TEST_CASE("wall repulsion points away from the nearer wall and rises "
          "linearly from 0 at the shark wall buffer to W_WALLS at the wall "
          "clearance") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_walls);
    float buffer = p.wall_buffer_dist;
    for (float clearance : {0.0f, 0.6f}) {
        MotionParams motion = SHARK_PARAMS;
        motion.wall_clearance = clearance;
        for (float depth : {0.0f, 0.25f, 0.5f, 0.9f}) {
            float d = clearance + (1.0f - depth) * buffer;
            float size = p.w_walls * depth;
            CAPTURE(clearance);
            CAPTURE(depth);
            struct Case {
                Vector2 pos;
                Vector2 away;
            };
            for (Case c : {Case{{d, MIDDLE.y}, {1, 0}},
                           Case{{STEER_WORLD.width - d, MIDDLE.y}, {-1, 0}},
                           Case{{MIDDLE.x, d}, {0, 1}},
                           Case{{MIDDLE.x, STEER_WORLD.height - d}, {0, -1}},
                           Case{{d, d}, {1, 1}},
                           Case{{STEER_WORLD.width - d, STEER_WORLD.height - d},
                                {-1, -1}}}) {
                CAPTURE(c.pos.x);
                CAPTURE(c.pos.y);
                float into_wall = std::atan2(c.away.y, -c.away.x);
                Vector2 a = steer({sharkAt(c.pos, into_wall)}, p, motion);
                CHECK(a.x == doctest::Approx(size * c.away.x).epsilon(1e-4));
                CHECK(a.y == doctest::Approx(size * c.away.y).epsilon(1e-4));
            }
        }
    }
}

namespace {

struct WallCase {
    Vector2 pos;
    Vector2 away;
    Vector2 along;
};

std::vector<WallCase> wallCasesAtDepth(float depth, float clearance,
                                       float buffer) {
    float d = clearance + (1.0f - depth) * buffer;
    return {{{d, MIDDLE.y}, {1, 0}, {0, 1}},
            {{STEER_WORLD.width - d, MIDDLE.y}, {-1, 0}, {0, -1}},
            {{MIDDLE.x, d}, {0, 1}, {-1, 0}},
            {{MIDDLE.x, STEER_WORLD.height - d}, {0, -1}, {1, 0}}};
}

float phiOf(Vector2 heading) { return std::atan2(-heading.y, heading.x); }

float pushAwayFromWall(const WallCase &c, float turned_away,
                       const SharkSteeringParams &p,
                       const MotionParams &motion) {
    Vector2 heading = c.along * std::cos(turned_away) +
                      c.away * std::sin(turned_away);
    Vector2 a = steer({sharkAt(c.pos, phiOf(heading))}, p, motion);
    return Vector2DotProduct(a, c.away);
}

} // namespace

TEST_CASE("wall repulsion is full with the heading parallel to the wall") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_walls);
    MotionParams motion = SHARK_PARAMS;
    motion.wall_clearance = 0.6f;
    for (float depth : {0.25f, 0.5f, 0.9f}) {
        for (const WallCase &c :
             wallCasesAtDepth(depth, motion.wall_clearance,
                              p.wall_buffer_dist)) {
            CAPTURE(depth);
            CAPTURE(c.pos.x);
            CAPTURE(c.pos.y);
            for (Vector2 along : {c.along, c.along * -1.0f}) {
                WallCase other_way = {c.pos, c.away, along};
                CHECK(pushAwayFromWall(other_way, 0.0f, p, motion) ==
                      doctest::Approx(p.w_walls * depth).epsilon(1e-4));
            }
        }
    }
}

TEST_CASE("wall repulsion is zero once the heading turns away from the wall "
          "by the wall fade angle or more") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_walls);
    MotionParams motion = SHARK_PARAMS;
    motion.wall_clearance = 0.6f;
    float fade = p.wall_fade_angle;
    for (const WallCase &c :
         wallCasesAtDepth(0.5f, motion.wall_clearance, p.wall_buffer_dist)) {
        CAPTURE(c.pos.x);
        CAPTURE(c.pos.y);
        for (float turned_away : {fade + 0.01f, 0.5f * (fade + PI / 2),
                                  PI / 2}) {
            CAPTURE(turned_away);
            Vector2 heading = c.along * std::cos(turned_away) +
                              c.away * std::sin(turned_away);
            Vector2 a = steer({sharkAt(c.pos, phiOf(heading))}, p, motion);
            CHECK(std::abs(a.x) <= 1e-5f);
            CHECK(std::abs(a.y) <= 1e-5f);
        }
    }
}

TEST_CASE("wall repulsion shrinks as the heading turns away from the wall "
          "within the wall fade angle") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_walls);
    MotionParams motion = SHARK_PARAMS;
    motion.wall_clearance = 0.6f;
    float fade = p.wall_fade_angle;
    for (const WallCase &c :
         wallCasesAtDepth(0.5f, motion.wall_clearance, p.wall_buffer_dist)) {
        CAPTURE(c.pos.x);
        CAPTURE(c.pos.y);
        float full = pushAwayFromWall(c, 0.0f, p, motion);
        float previous = full;
        for (float fraction : {0.25f, 0.5f, 0.75f}) {
            CAPTURE(fraction);
            float push = pushAwayFromWall(c, fraction * fade, p, motion);
            CHECK(push > 0.0f);
            CHECK(push < previous);
            previous = push;
        }
    }
}

TEST_CASE("wall repulsion near a corner fades each wall on its own") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_walls);
    MotionParams motion = SHARK_PARAMS;
    motion.wall_clearance = 0.6f;
    float depth = 0.5f;
    float d = motion.wall_clearance + (1.0f - depth) * p.wall_buffer_dist;
    float steeply_away = p.wall_fade_angle + 0.3f;
    Vector2 away_from_left_into_top = {std::sin(steeply_away),
                                       -std::cos(steeply_away)};
    Vector2 a = steer({sharkAt({d, d}, phiOf(away_from_left_into_top))}, p,
                      motion);
    CHECK(std::abs(a.x) <= 1e-5f);
    CHECK(a.y == doctest::Approx(p.w_walls * depth).epsilon(1e-4));
}

namespace {

Shark hungryShark(Vector2 nose, float hunger, Vector2 target_pos,
                  int target_index = 3) {
    Shark s = sharkAt(nose, 0.6f, hunger);
    Vector2 rel = target_pos - nose;
    s.target = {target_index, rel, Vector2Length(rel)};
    return s;
}

} // namespace

TEST_CASE("the chase points toward the target with size W_CHASE times "
          "hunger times (1 - distance / sight range)") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_chase);
    float sight = p.sight_range;
    for (float hunger : {0.2f, 0.65f, 1.0f}) {
        for (float fraction : {0.05f, 0.3f, 0.7f, 0.98f}) {
            for (float bearing : {0.0f, 1.1f, 2.9f, 4.5f}) {
                CAPTURE(hunger);
                CAPTURE(fraction);
                CAPTURE(bearing);
                Vector2 toward = unitAt(bearing);
                Shark s = hungryShark(MIDDLE, hunger,
                                      MIDDLE + toward * (fraction * sight));
                float size = p.w_chase * hunger * (1.0f - fraction);
                Vector2 a = steer({s}, p);
                CHECK(a.x == doctest::Approx(size * toward.x).epsilon(1e-4));
                CHECK(a.y == doctest::Approx(size * toward.y).epsilon(1e-4));
            }
        }
    }
}

TEST_CASE("the chase is zero with no target") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_chase);
    Shark s = hungryShark(MIDDLE, 1.0f,
                          MIDDLE + unitAt(0.8f) * (0.4f * p.sight_range), -1);
    Vector2 a = steer({s}, p);
    CHECK(a.x == 0.0f);
    CHECK(a.y == 0.0f);
}

TEST_CASE("the chase is zero with zero hunger") {
    SharkSteeringParams p = only(&SharkSteeringParams::w_chase);
    Shark s = hungryShark(MIDDLE, 0.0f,
                          MIDDLE + unitAt(2.0f) * (0.4f * p.sight_range));
    Vector2 a = steer({s}, p);
    CHECK(a.x == 0.0f);
    CHECK(a.y == 0.0f);
}
