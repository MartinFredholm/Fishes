#include "doctest/doctest.h"

#include "simulation.h"
#include "raymath.h"
#include "test_support.h"
#include <cmath>
#include <vector>

namespace {

constexpr MotionParams CONTROL_MOTION = {.v_min = 0.5f,
                                         .v_cruise = 1.0f,
                                         .v_max = 2.0f,
                                         .r_max = 1.5f,
                                         .T_v = 0.5f,
                                         .T_r = 0.2f,
                                         .K_phi = 3.0f,
                                         .tau = 0.4f,
                                         .wall_clearance = 0.0f};

const std::vector<float> HEADINGS = {0.0f, 0.7f, 2.5f, -1.2f, -3.0f};

Vector2 screenLeftOf(Vector2 heading) { return {heading.y, -heading.x}; }

Vector2 mirrorAcross(Vector2 a, Vector2 heading) {
    return 2.0f * Vector2DotProduct(a, heading) * heading - a;
}

std::vector<Vector2> sampleAccelerations() {
    std::vector<Vector2> samples;
    for (float magnitude : {0.1f, 1.0f, 4.0f, 30.0f})
        for (int k = 0; k < 16; ++k) {
            float angle = 2.0f * PI * (k + 0.37f) / 16.0f;
            samples.push_back(
                {magnitude * std::cos(angle), magnitude * std::sin(angle)});
        }
    return samples;
}

} // namespace

TEST_CASE("getCommands turns positive toward screen-left of the heading and "
          "negative toward screen-right") {
    for (float phi : HEADINGS) {
        Kinematics kin = kinAt({5.0f, 5.0f}, phi, CONTROL_MOTION.v_cruise);
        Vector2 left = screenLeftOf(kin.heading);
        for (float forward : {-0.5f, 0.0f, 0.5f}) {
            Vector2 toward_left = 2.0f * left + forward * kin.heading;
            Vector2 toward_right = -2.0f * left + forward * kin.heading;
            CAPTURE(phi);
            CAPTURE(forward);
            CHECK(getCommands(toward_left, kin, CONTROL_MOTION).r_cmd > 0.0f);
            CHECK(getCommands(toward_right, kin, CONTROL_MOTION).r_cmd < 0.0f);
        }
    }
}

TEST_CASE("getCommands negates r_cmd when the acceleration is mirrored across "
          "the heading") {
    for (float phi : HEADINGS)
        for (float v : {0.3f, 1.0f, 2.5f}) {
            Kinematics kin = kinAt({5.0f, 5.0f}, phi, v);
            for (Vector2 a : sampleAccelerations()) {
                Commands original = getCommands(a, kin, CONTROL_MOTION);
                Commands mirrored =
                    getCommands(mirrorAcross(a, kin.heading), kin,
                                CONTROL_MOTION);
                CAPTURE(phi);
                CAPTURE(v);
                CAPTURE(a.x);
                CAPTURE(a.y);
                CHECK(mirrored.r_cmd ==
                      doctest::Approx(-original.r_cmd).epsilon(1e-4));
                CHECK(mirrored.v_cmd ==
                      doctest::Approx(original.v_cmd).epsilon(1e-4));
            }
        }
}

TEST_CASE("getCommands keeps r_cmd and v_cmd within the motion limits") {
    for (float phi : HEADINGS)
        for (float v : {0.0f, 0.3f, 1.0f, 2.5f, 4.0f}) {
            Kinematics kin = kinAt({5.0f, 5.0f}, phi, v);
            for (Vector2 a : sampleAccelerations()) {
                Commands cmd = getCommands(a, kin, CONTROL_MOTION);
                CAPTURE(phi);
                CAPTURE(v);
                CAPTURE(a.x);
                CAPTURE(a.y);
                CHECK(std::abs(cmd.r_cmd) <= CONTROL_MOTION.r_max);
                CHECK(cmd.v_cmd >= CONTROL_MOTION.v_min);
                CHECK(cmd.v_cmd <= CONTROL_MOTION.v_max);
            }
        }
}

TEST_CASE("getCommands with zero desired acceleration holds the heading and "
          "the clamped speed") {
    constexpr float ZERO_TURN_TOLERANCE = 1e-5f;
    for (float phi : HEADINGS)
        for (float v : {0.2f, 0.8f, 1.6f, 3.0f}) {
            Kinematics kin = kinAt({5.0f, 5.0f}, phi, v);
            Commands cmd = getCommands({0.0f, 0.0f}, kin, CONTROL_MOTION);
            CAPTURE(phi);
            CAPTURE(v);
            CHECK(std::abs(cmd.r_cmd) < ZERO_TURN_TOLERANCE);
            CHECK(cmd.v_cmd ==
                  doctest::Approx(std::clamp(v, CONTROL_MOTION.v_min,
                                             CONTROL_MOTION.v_max)));
        }
}

namespace {

constexpr World SAFETY_WORLD = {20.0f, 12.0f};

constexpr SafetyParams SAFETY = {.wall_buffer_dist = 2.0f,
                                 .safety_margin = 0.1f};

constexpr float SPEED = 1.0f;
constexpr float TURN_RADIUS = SPEED / CONTROL_MOTION.r_max;
constexpr float MARGIN = SPEED * CONTROL_MOTION.T_r + SAFETY.safety_margin;

constexpr float UP = PI / 2.0f;
constexpr float DOWN = -PI / 2.0f;

constexpr Commands FAST_LEFT_TURN = {1.8f, 0.4f};
constexpr Commands SLOW_LEFT_TURN = {0.6f, 0.4f};

Commands filtered(Commands cmd, const Kinematics &kin,
                  const MotionParams &motion = CONTROL_MOTION,
                  World world = SAFETY_WORLD) {
    return safetyFilter(cmd, kin, motion, SAFETY, world);
}

void checkUnchanged(Commands out, Commands in) {
    CHECK(out.v_cmd == in.v_cmd);
    CHECK(out.r_cmd == in.r_cmd);
}

} // namespace

TEST_CASE("safety filter passes commands far from the walls") {
    Vector2 centre = {SAFETY_WORLD.width / 2, SAFETY_WORLD.height / 2};
    for (float phi : HEADINGS) {
        CAPTURE(phi);
        checkUnchanged(filtered(FAST_LEFT_TURN, kinAt(centre, phi, SPEED)),
                       FAST_LEFT_TURN);
    }
}

TEST_CASE("safety filter passes commands when one turn circle clears the "
          "walls by the margin") {
    float y = MARGIN + 0.02f;
    Kinematics along_top_wall = kinAt({10.0f, y}, 0.0f, SPEED);
    checkUnchanged(filtered(FAST_LEFT_TURN, along_top_wall), FAST_LEFT_TURN);
}

TEST_CASE("safety filter passes commands when heading away from a wall "
          "within the buffer") {
    float y = 0.5f * TURN_RADIUS;
    for (float phi : {DOWN, DOWN + 0.6f, DOWN - 0.6f}) {
        CAPTURE(phi);
        checkUnchanged(filtered(FAST_LEFT_TURN, kinAt({10.0f, y}, phi, SPEED)),
                       FAST_LEFT_TURN);
    }
}

TEST_CASE("safety filter turns fully toward the side with more clearance") {
    SUBCASE("along the top wall, turn circle on the left too close") {
        float y = MARGIN - 0.02f;
        Kinematics kin = kinAt({10.0f, y}, 0.0f, SPEED, 0.5f);
        Commands out = filtered(FAST_LEFT_TURN, kin);
        CHECK(out.r_cmd == -CONTROL_MOTION.r_max);
    }
    SUBCASE("toward the top wall near the left wall turns right") {
        Kinematics kin = kinAt({2.0f * TURN_RADIUS - MARGIN,
                                TURN_RADIUS + MARGIN / 2},
                               UP, SPEED, 0.5f);
        CHECK(filtered(FAST_LEFT_TURN, kin).r_cmd == -CONTROL_MOTION.r_max);
    }
    SUBCASE("toward the top wall near the right wall turns left") {
        Kinematics kin =
            kinAt({SAFETY_WORLD.width - (2.0f * TURN_RADIUS - MARGIN),
                   TURN_RADIUS + MARGIN / 2},
                  UP, SPEED, -0.5f);
        CHECK(filtered(FAST_LEFT_TURN, kin).r_cmd == CONTROL_MOTION.r_max);
    }
}

TEST_CASE("safety filter keeps the current turn direction on a tie") {
    Vector2 facing_top_wall_midway = {SAFETY_WORLD.width / 2,
                                      0.5f * TURN_RADIUS};
    CHECK(filtered(FAST_LEFT_TURN,
                   kinAt(facing_top_wall_midway, UP, SPEED, 0.3f))
              .r_cmd == CONTROL_MOTION.r_max);
    CHECK(filtered(FAST_LEFT_TURN,
                   kinAt(facing_top_wall_midway, UP, SPEED, -0.3f))
              .r_cmd == -CONTROL_MOTION.r_max);
}

TEST_CASE("safety filter caps the speed at v_cruise when it takes over") {
    Kinematics facing_top_wall =
        kinAt({SAFETY_WORLD.width / 2, 0.5f * TURN_RADIUS}, UP, SPEED);
    CHECK(filtered(FAST_LEFT_TURN, facing_top_wall).v_cmd ==
          CONTROL_MOTION.v_cruise);
    CHECK(filtered(SLOW_LEFT_TURN, facing_top_wall).v_cmd ==
          SLOW_LEFT_TURN.v_cmd);
}

TEST_CASE("safety filter with a wall clearance equals a smaller world without "
          "one") {
    constexpr float CLEARANCE = 0.7f;
    MotionParams with_clearance = CONTROL_MOTION;
    with_clearance.wall_clearance = CLEARANCE;
    World smaller = {SAFETY_WORLD.width - 2 * CLEARANCE,
                     SAFETY_WORLD.height - 2 * CLEARANCE};

    int overridden = 0;
    for (float x = CLEARANCE + 0.013f; x < SAFETY_WORLD.width - CLEARANCE;
         x += 0.37f)
        for (float y = CLEARANCE + 0.029f; y < SAFETY_WORLD.height - CLEARANCE;
             y += 0.31f)
            for (int k = 0; k < 8; ++k)
                for (float r : {-0.4f, 0.4f}) {
                    float phi = 2.0f * PI * (k + 0.21f) / 8.0f;
                    Kinematics in_world = kinAt({x, y}, phi, SPEED, r);
                    Kinematics in_smaller =
                        kinAt({x - CLEARANCE, y - CLEARANCE}, phi, SPEED, r);
                    Commands a =
                        filtered(FAST_LEFT_TURN, in_world, with_clearance);
                    Commands b = filtered(FAST_LEFT_TURN, in_smaller,
                                          CONTROL_MOTION, smaller);
                    CAPTURE(x);
                    CAPTURE(y);
                    CAPTURE(phi);
                    CHECK(a.v_cmd == b.v_cmd);
                    CHECK(a.r_cmd == b.r_cmd);
                    overridden += (a.r_cmd != FAST_LEFT_TURN.r_cmd);
                }
    CHECK(overridden > 0);
}

TEST_CASE("review: safety filter passes commands when only the left turn "
          "circle clears the walls by the margin, and takes over just inside "
          "it") {
    Kinematics clear = kinAt(
        {10.0f, SAFETY_WORLD.height - (MARGIN + 0.02f)}, 0.0f, SPEED, -0.5f);
    checkUnchanged(filtered(FAST_LEFT_TURN, clear), FAST_LEFT_TURN);

    Kinematics too_close = kinAt(
        {10.0f, SAFETY_WORLD.height - (MARGIN - 0.02f)}, 0.0f, SPEED, -0.5f);
    CHECK(filtered(FAST_LEFT_TURN, too_close).r_cmd == CONTROL_MOTION.r_max);
}

TEST_CASE("review: safety filter passes commands when heading away from "
          "each wall within the buffer") {
    float gap = 0.5f * TURN_RADIUS;
    float mid_x = SAFETY_WORLD.width / 2;
    float mid_y = SAFETY_WORLD.height / 2;
    struct Case {
        Vector2 pos;
        float phi;
    };
    for (Case c : {Case{{gap, mid_y}, 0.0f},
                   Case{{SAFETY_WORLD.width - gap, mid_y}, PI},
                   Case{{mid_x, gap}, DOWN},
                   Case{{mid_x, SAFETY_WORLD.height - gap}, UP}}) {
        CAPTURE(c.pos.x);
        CAPTURE(c.pos.y);
        checkUnchanged(filtered(FAST_LEFT_TURN, kinAt(c.pos, c.phi, SPEED)),
                       FAST_LEFT_TURN);
        Kinematics toward = kinAt(c.pos, c.phi + PI, SPEED);
        CHECK(std::abs(filtered(FAST_LEFT_TURN, toward).r_cmd) ==
              CONTROL_MOTION.r_max);
    }
}
