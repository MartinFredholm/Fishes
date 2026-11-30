#include "doctest/doctest.h"

#include "motion.h"
#include "shark_avoidance.h"
#include "simulation.h"
#include "test_support.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

constexpr Commands STRAIGHT_AT_CRUISE = {.v_cmd = 1.0f, .r_cmd = 0.0f};
constexpr float FRAME_DT = 1.0f / 60.0f;
constexpr float ENCOUNTER_SECONDS = 10.0f;
constexpr int PROBE_SAMPLES_PER_SEGMENT = 11;

struct SimShark {
    Kinematics kin;
    SharkBody body;
};

SimShark spawn(Vector2 nose, float phi) {
    Kinematics kin = kinAt(nose, phi, SHARK_PARAMS.v_cruise);
    return {kin, seedSharkBody(kin, bodyParams(0.1f))};
}

float bodyLineDistance(const std::vector<Vector2> &a,
                       const std::vector<Vector2> &b) {
    float best = INFINITY;
    for (size_t i = 1; i < a.size(); ++i)
        for (int k = 0; k < PROBE_SAMPLES_PER_SEGMENT; ++k) {
            float t = (float)k / (PROBE_SAMPLES_PER_SEGMENT - 1);
            Vector2 p = {a[i - 1].x + (a[i].x - a[i - 1].x) * t,
                         a[i - 1].y + (a[i].y - a[i - 1].y) * t};
            best = std::min(best, dist(p, nearestPointOnBodyLine(p, b)));
        }
    return best;
}

float closestApproachWithAvoidance(SimShark a, SimShark b) {
    float closest = bodyLineDistance(a.body.body_line, b.body.body_line);
    for (int k = 0; k < (int)(ENCOUNTER_SECONDS / FRAME_DT); ++k) {
        Commands cmd_a = avoidSharks(a.kin, STRAIGHT_AT_CRUISE,
                                     {{b.kin, b.body.body_line}}, SHARK_PARAMS,
                                     TEST_WORLD);
        Commands cmd_b = avoidSharks(b.kin, STRAIGHT_AT_CRUISE,
                                     {{a.kin, a.body.body_line}}, SHARK_PARAMS,
                                     TEST_WORLD);
        a.kin = integrate(a.kin, cmd_a, SHARK_PARAMS, FRAME_DT);
        b.kin = integrate(b.kin, cmd_b, SHARK_PARAMS, FRAME_DT);
        a.body = updateSharkBody(a.body, a.kin, bodyParams(0.1f), FRAME_DT);
        b.body = updateSharkBody(b.body, b.kin, bodyParams(0.1f), FRAME_DT);
        closest = std::min(closest, bodyLineDistance(a.body.body_line,
                                                     b.body.body_line));
    }
    return closest;
}

} // namespace

TEST_SUITE("shark encounters") {

TEST_CASE("positive turn rate through integrate bends the body line to "
          "screen-left") {
    SimShark s = spawn({15.0f, 8.0f}, 0.0f);
    constexpr Commands FULL_LEFT = {.v_cmd = 1.0f, .r_cmd = 0.8f};
    for (int k = 0; k < 120; ++k) {
        s.kin = integrate(s.kin, FULL_LEFT, SHARK_PARAMS, FRAME_DT);
        s.body = updateSharkBody(s.body, s.kin, bodyParams(0.1f), FRAME_DT);
    }
    CHECK(s.kin.pos.y < 8.0f);
    CHECK(cross(s.body.body_line[2], s.body.body_line[1],
                s.body.body_line[0]) < 0.0f);
}

TEST_CASE("head-on, both sharks running avoidance on real body lines: no "
          "shark contact") {
    CHECK(closestApproachWithAvoidance(spawn({9.0f, 8.0f}, 0.0f),
                                       spawn({21.0f, 8.0f}, PI_D)) >=
          SHARK_CONTACT_DISTANCE);
}

TEST_CASE("crossing at right angles, both running avoidance on real body "
          "lines: no shark contact") {
    CHECK(closestApproachWithAvoidance(spawn({10.0f, 8.0f}, 0.0f),
                                       spawn({15.0f, 13.0f}, PI_D / 2)) >=
          SHARK_CONTACT_DISTANCE);
}

TEST_CASE("one shark aimed at the other's tail half: no shark contact") {
    CHECK(closestApproachWithAvoidance(spawn({15.0f, 12.0f}, PI_D / 2),
                                       spawn({16.5f, 8.0f}, 0.0f)) >=
          SHARK_CONTACT_DISTANCE);
}

}

namespace {

constexpr World SEAM_WORLD = {20.0f, 12.0f};
constexpr float SEAM_CELL_SIZE = 1.0f;
constexpr float RIGHT = 0.0f;
constexpr float LEFT_PHI = PI_D;

constexpr MotionParams SEAM_FISH = {.v_min = 0.3f,
                                    .v_cruise = 0.7f,
                                    .v_max = 1.4f,
                                    .r_max = 5.0f,
                                    .T_v = 0.1f,
                                    .T_r = 0.1f,
                                    .K_phi = 4.0f,
                                    .tau = 0.25f,
                                    .wall_clearance = 0.0f};

constexpr FishSteeringParams FLEE_ONLY = {.sight_range = 1.0f,
                                          .comfort_range = 0.4f,
                                          .flee_range = 3.0f,
                                          .escape_range = 2.0f,
                                          .break_angle = 0.9f,
                                          .wall_buffer_dist = 1.0f,
                                          .w_walls = 0.0f,
                                          .w_separation = 0.0f,
                                          .w_coherence = 0.0f,
                                          .w_flee = 3.5f,
                                          .T_align = 0.4f,
                                          .T_cruise = 0.6f};

constexpr HuntingParams SEAM_HUNTING = {.sight_range = 5.0f,
                                        .hunger_rate = 0.1f,
                                        .eat_distance = 0.3f,
                                        .eat_duration = 2.0f,
                                        .eat_heading_angle = 0.5f};

constexpr SharkSteeringParams CHASE_ONLY = {.sight_range =
                                                SEAM_HUNTING.sight_range,
                                            .comfort_range = 4.0f,
                                            .wall_buffer_dist = 1.0f,
                                            .w_walls = 0.0f,
                                            .w_separation = 0.0f,
                                            .w_chase = 2.5f,
                                            .T_cruise = 0.5f};

Fish liveFish(Vector2 pos, float phi, float v) {
    Fish f{};
    f.kin = kinAt(pos, phi, v);
    return f;
}

Shark seamShark(Vector2 nose, float phi) {
    Shark s{};
    s.kin = kinAt(nose, phi, SHARK_PARAMS.v_cruise);
    s.body = seedSharkBody(s.kin, bodyParams(0.1f));
    return s;
}

Commands fishCommandsFleeing(const Fish &fish, const Shark &shark) {
    std::vector<Fish> school = {fish};
    Grid grid(SEAM_WORLD, SEAM_CELL_SIZE);
    grid.build(school);
    Vector2 a = desiredFishAcceleration(0, {shark}, school, SEAM_FISH, grid,
                                        FLEE_ONLY, SEAM_WORLD);
    return getCommands(a, fish.kin, SEAM_FISH);
}

Shark sharkTargeting(const std::vector<Fish> &fish, Shark shark) {
    Grid grid(SEAM_WORLD, SEAM_CELL_SIZE);
    grid.build(fish);
    shark.target = sharkGetTarget(0, {shark}, fish, grid, SEAM_HUNTING);
    return shark;
}

} // namespace

TEST_SUITE("simulation seams") {

TEST_CASE("a fish with a shark's body line on its right turns screen-left, "
          "away from it, and on its left turns screen-right") {
    Shark shark = seamShark({8.0f, 6.0f}, LEFT_PHI);
    REQUIRE(shark.body.body_line.back().x > shark.kin.pos.x);
    constexpr float SIDE_GAP = 1.0f;
    Fish above = liveFish({10.0f, 6.0f - SIDE_GAP}, RIGHT, SEAM_FISH.v_cruise);
    Fish below = liveFish({10.0f, 6.0f + SIDE_GAP}, RIGHT, SEAM_FISH.v_cruise);

    Commands away_up = fishCommandsFleeing(above, shark);
    Commands away_down = fishCommandsFleeing(below, shark);
    CHECK(away_up.r_cmd > 0.0f);
    CHECK(away_down.r_cmd < 0.0f);
    CHECK(away_up.r_cmd == doctest::Approx(-away_down.r_cmd).epsilon(1e-4));

    Kinematics kin = above.kin;
    constexpr float STEP = 1.0f / 60.0f;
    for (int k = 0; k < 30; ++k)
        kin = integrate(kin, away_up, SEAM_FISH, STEP);
    CHECK(kin.pos.y < above.kin.pos.y);
}

TEST_CASE("the target hunting selects makes the chase point from the nose to "
          "that fish and turns the shark toward it") {
    Shark shark = seamShark({10.0f, 6.0f}, RIGHT);
    shark.hunger.value = 1.0f;
    for (float side : {-1.0f, 1.0f}) {
        CAPTURE(side);
        Vector2 near = {12.0f, 6.0f + side * 1.0f};
        Vector2 far = {13.5f, 6.0f - side * 1.5f};
        std::vector<Fish> fish = {liveFish(far, RIGHT, 0.5f),
                                  liveFish(near, RIGHT, 0.5f)};
        Shark hunting = sharkTargeting(fish, shark);
        REQUIRE(hunting.target.index == 1);

        Vector2 a = desiredSharkAcceleration(0, {hunting}, SHARK_PARAMS,
                                             CHASE_ONLY, SEAM_WORLD);
        float d = dist(near, shark.kin.pos);
        float size = CHASE_ONLY.w_chase * (1.0f - d / CHASE_ONLY.sight_range);
        CHECK(a.x == doctest::Approx(size * (near.x - shark.kin.pos.x) / d)
                         .epsilon(1e-4));
        CHECK(a.y == doctest::Approx(size * (near.y - shark.kin.pos.y) / d)
                         .epsilon(1e-4));

        Commands cmd = getCommands(a, hunting.kin, SHARK_PARAMS);
        bool fish_is_screen_left = side < 0.0f;
        CHECK((cmd.r_cmd > 0.0f) == fish_is_screen_left);
    }
}

TEST_CASE("a shark eats the fish it selected, reports where it was, and does "
          "not select it again") {
    Shark shark = seamShark({10.0f, 6.0f}, RIGHT);
    shark.hunger = {.value = 0.7f, .time = SEAM_HUNTING.eat_duration + 0.1f};
    Vector2 prey = {10.0f + 0.5f * SEAM_HUNTING.eat_distance, 6.0f};
    std::vector<Fish> fish = {liveFish(prey, RIGHT, 0.5f)};

    std::vector<Shark> sharks = {sharkTargeting(fish, shark)};
    REQUIRE(sharks[0].target.index == 0);
    std::vector<Vector2> killed = killFish(sharks, fish, SEAM_HUNTING);

    REQUIRE(killed.size() == 1);
    CHECK(killed[0].x == prey.x);
    CHECK(killed[0].y == prey.y);
    CHECK(fish[0].dead);
    CHECK(sharks[0].hunger.value == 0.0f);
    CHECK(sharks[0].hunger.time == 0.0f);
    CHECK(sharkTargeting(fish, sharks[0]).target.index == -1);
}

TEST_CASE("shark avoidance gets every other shark's state and body line, never "
          "the shark itself") {
    std::vector<Shark> sharks = {seamShark({4.0f, 3.0f}, RIGHT),
                                 seamShark({12.0f, 5.0f}, LEFT_PHI),
                                 seamShark({8.0f, 9.0f}, PI_D / 2)};
    for (int i = 0; i < (int)sharks.size(); ++i) {
        CAPTURE(i);
        std::vector<OtherShark> others = otherSharks(i, sharks);
        REQUIRE(others.size() == sharks.size() - 1);
        int k = 0;
        for (int j = 0; j < (int)sharks.size(); ++j) {
            if (j == i)
                continue;
            CHECK(others[k].kin.pos.x == sharks[j].kin.pos.x);
            CHECK(others[k].kin.pos.y == sharks[j].kin.pos.y);
            CHECK(others[k].kin.phi == sharks[j].kin.phi);
            CHECK(others[k].body_line.size() ==
                  sharks[j].body.body_line.size());
            CHECK(others[k].body_line.back().x ==
                  sharks[j].body.body_line.back().x);
            CHECK(others[k].body_line.back().y ==
                  sharks[j].body.body_line.back().y);
            ++k;
        }
    }
}

}
