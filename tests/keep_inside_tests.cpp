#include "doctest/doctest.h"

#include "simulation.h"
#include "test_support.h"
#include <vector>

namespace {

constexpr World SMALL_WORLD = {10.0f, 6.0f};

constexpr MotionParams FISH_PARAMS = {.v_min = 0.4f,
                                      .v_cruise = 0.6f,
                                      .v_max = 1.5f,
                                      .r_max = 6.0f,
                                      .T_v = 0.12f,
                                      .T_r = 0.08f,
                                      .K_phi = 5.0f,
                                      .tau = 0.3f,
                                      .wall_clearance = 0.2f};

constexpr float OUTSIDE = 1.5f;

std::vector<Vector2> outsidePoints(World world) {
    float left = -OUTSIDE, right = world.width + OUTSIDE;
    float top = -OUTSIDE, bottom = world.height + OUTSIDE;
    float mid_x = world.width / 2, mid_y = world.height / 2;
    return {{left, mid_y},  {right, mid_y}, {mid_x, top},  {mid_x, bottom},
            {left, top},    {right, top},   {left, bottom}, {right, bottom}};
}

Fish fishAt(Vector2 pos, float phi = 0.7f) {
    Fish f{};
    f.kin = kinAt(pos, phi, 0.5f, 1.2f);
    return f;
}

Shark sharkAt(Vector2 nose, float phi = 2.1f) {
    Shark s{};
    s.kin = kinAt(nose, phi, 1.0f, -0.4f);
    s.body = seedSharkBody(s.kin, bodyParams(0.1f));
    s.hunger = {0.3f, 1.7f};
    s.target = {4, {0.5f, -0.2f}, 0.54f};
    return s;
}

bool insideInset(Vector2 p, float clearance, World world) {
    return p.x >= clearance && p.x <= world.width - clearance &&
           p.y >= clearance && p.y <= world.height - clearance;
}

} // namespace

TEST_CASE("keep inside puts every fish and shark nose inside the world, "
          "inset by its wall clearance") {
    std::vector<Fish> fish;
    std::vector<Shark> sharks;
    for (Vector2 p : outsidePoints(SMALL_WORLD)) {
        fish.push_back(fishAt(p));
        sharks.push_back(sharkAt(p));
    }

    keepInside(SMALL_WORLD, fish, sharks, FISH_PARAMS, SHARK_PARAMS);

    for (const Fish &f : fish)
        CHECK(insideInset(f.kin.pos, FISH_PARAMS.wall_clearance, SMALL_WORLD));
    for (const Shark &s : sharks)
        CHECK(insideInset(s.kin.pos, SHARK_PARAMS.wall_clearance, SMALL_WORLD));
}

TEST_CASE("keep inside moves a fish that is in the world but within its wall "
          "clearance") {
    float inside_clearance = FISH_PARAMS.wall_clearance / 2;
    std::vector<Fish> fish = {fishAt({inside_clearance, inside_clearance})};
    std::vector<Shark> sharks;

    keepInside(SMALL_WORLD, fish, sharks, FISH_PARAMS, SHARK_PARAMS);

    CHECK(insideInset(fish[0].kin.pos, FISH_PARAMS.wall_clearance,
                      SMALL_WORLD));
}

TEST_CASE("keep inside leaves fish and sharks that were inside unchanged") {
    float x = SMALL_WORLD.width / 3, y = SMALL_WORLD.height / 2;
    std::vector<Fish> fish = {fishAt({x, y})};
    std::vector<Shark> sharks = {sharkAt({x, y})};
    Fish fish_before = fish[0];
    Shark shark_before = sharks[0];

    keepInside(SMALL_WORLD, fish, sharks, FISH_PARAMS, SHARK_PARAMS);

    CHECK(fish[0].kin.pos.x == fish_before.kin.pos.x);
    CHECK(fish[0].kin.pos.y == fish_before.kin.pos.y);
    CHECK(sharks[0].kin.pos.x == shark_before.kin.pos.x);
    CHECK(sharks[0].kin.pos.y == shark_before.kin.pos.y);
    REQUIRE(sharks[0].body.spine.size() == shark_before.body.spine.size());
    for (size_t k = 0; k < shark_before.body.spine.size(); ++k) {
        CHECK(sharks[0].body.spine[k].x == shark_before.body.spine[k].x);
        CHECK(sharks[0].body.spine[k].y == shark_before.body.spine[k].y);
    }
    REQUIRE(sharks[0].body.path.size() == shark_before.body.path.size());
    for (size_t k = 0; k < shark_before.body.path.size(); ++k) {
        CHECK(sharks[0].body.path[k].pos.x == shark_before.body.path[k].pos.x);
        CHECK(sharks[0].body.path[k].pos.y == shark_before.body.path[k].pos.y);
    }
}

TEST_CASE("keep inside keeps a moved fish's heading, speed and yaw rate") {
    std::vector<Fish> fish;
    for (Vector2 p : outsidePoints(SMALL_WORLD))
        fish.push_back(fishAt(p));
    std::vector<Fish> before = fish;
    std::vector<Shark> sharks;

    keepInside(SMALL_WORLD, fish, sharks, FISH_PARAMS, SHARK_PARAMS);

    for (size_t i = 0; i < fish.size(); ++i) {
        CHECK(fish[i].kin.phi == before[i].kin.phi);
        CHECK(fish[i].kin.heading.x == before[i].kin.heading.x);
        CHECK(fish[i].kin.heading.y == before[i].kin.heading.y);
        CHECK(fish[i].kin.v == before[i].kin.v);
        CHECK(fish[i].kin.r == before[i].kin.r);
    }
}

TEST_CASE("keep inside translates a moved shark as a whole and keeps its "
          "motion, hunger and target") {
    std::vector<Fish> fish;
    std::vector<Shark> sharks;
    for (Vector2 p : outsidePoints(SMALL_WORLD))
        sharks.push_back(sharkAt(p));
    std::vector<Shark> before = sharks;

    keepInside(SMALL_WORLD, fish, sharks, FISH_PARAMS, SHARK_PARAMS);

    for (size_t i = 0; i < sharks.size(); ++i) {
        const Shark &s = sharks[i];
        const Shark &b = before[i];
        Vector2 offset = {s.kin.pos.x - b.kin.pos.x, s.kin.pos.y - b.kin.pos.y};
        CHECK((offset.x != 0.0f || offset.y != 0.0f));

        REQUIRE(s.body.path.size() == b.body.path.size());
        REQUIRE(!b.body.path.empty());
        for (size_t k = 0; k < b.body.path.size(); ++k) {
            CHECK(s.body.path[k].pos.x ==
                  doctest::Approx(b.body.path[k].pos.x + offset.x));
            CHECK(s.body.path[k].pos.y ==
                  doctest::Approx(b.body.path[k].pos.y + offset.y));
            CHECK(s.body.path[k].arc == b.body.path[k].arc);
        }
        REQUIRE(s.body.spine.size() == b.body.spine.size());
        REQUIRE(!b.body.spine.empty());
        for (size_t k = 0; k < b.body.spine.size(); ++k) {
            CHECK(s.body.spine[k].x ==
                  doctest::Approx(b.body.spine[k].x + offset.x));
            CHECK(s.body.spine[k].y ==
                  doctest::Approx(b.body.spine[k].y + offset.y));
        }
        REQUIRE(s.body.body_line.size() == b.body.body_line.size());
        for (size_t k = 0; k < b.body.body_line.size(); ++k) {
            CHECK(s.body.body_line[k].x ==
                  doctest::Approx(b.body.body_line[k].x + offset.x));
            CHECK(s.body.body_line[k].y ==
                  doctest::Approx(b.body.body_line[k].y + offset.y));
        }

        CHECK(s.kin.phi == b.kin.phi);
        CHECK(s.kin.heading.x == b.kin.heading.x);
        CHECK(s.kin.heading.y == b.kin.heading.y);
        CHECK(s.kin.v == b.kin.v);
        CHECK(s.kin.r == b.kin.r);
        CHECK(s.hunger.value == b.hunger.value);
        CHECK(s.hunger.time == b.hunger.time);
        CHECK(s.target.index == b.target.index);
        CHECK(s.target.relative_pos.x == b.target.relative_pos.x);
        CHECK(s.target.relative_pos.y == b.target.relative_pos.y);
        CHECK(s.target.distance == b.target.distance);
    }
}
