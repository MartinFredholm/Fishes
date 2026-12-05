#include "doctest/doctest.h"

#include "simulation.h"
#include "raymath.h"
#include "test_support.h"
#include <vector>

namespace {

constexpr World HUNT_WORLD = {20.0f, 12.0f};
constexpr float HUNT_CELL_SIZE = 1.0f;

constexpr HuntingParams HUNTING = {.sight_range = 3.0f,
                                   .hunger_rate = 0.1f,
                                   .eat_distance = 0.4f,
                                   .eat_duration = 4.0f,
                                   .eat_heading_angle = 0.6f};

const Vector2 SHARK_NOSE = {10.0f, 6.0f};

Shark sharkAt(Vector2 nose, float phi) {
    Shark s{};
    s.kin = kinAt(nose, phi, 1.0f);
    return s;
}

Fish fishAt(Vector2 pos, float phi = 0.0f, bool dead = false) {
    Fish f{};
    f.kin = kinAt(pos, phi, 0.5f);
    f.dead = dead;
    return f;
}

Target targetOf(const std::vector<Fish> &fish) {
    std::vector<Shark> sharks = {sharkAt(SHARK_NOSE, 0.0f)};
    Grid grid(HUNT_WORLD, HUNT_CELL_SIZE);
    grid.build(fish);
    return sharkGetTarget(0, sharks, fish, grid, HUNTING);
}

} // namespace

TEST_CASE("target selection picks the closest live fish within sight range") {
    float sight = HUNTING.sight_range;
    std::vector<Fish> fish = {
        fishAt(SHARK_NOSE + Vector2{0.8f * sight, 0.0f}),
        fishAt(SHARK_NOSE + Vector2{0.0f, -0.3f * sight}),
        fishAt(SHARK_NOSE + Vector2{-0.5f * sight, 0.2f * sight}),
    };
    Target t = targetOf(fish);
    CHECK(t.index == 1);
    CHECK(t.distance == doctest::Approx(0.3f * sight));
    CHECK(t.relative_pos.x == doctest::Approx(0.0f));
    CHECK(t.relative_pos.y == doctest::Approx(-0.3f * sight));
}

TEST_CASE("target selection ignores dead fish") {
    float sight = HUNTING.sight_range;
    std::vector<Fish> fish = {
        fishAt(SHARK_NOSE + Vector2{0.1f * sight, 0.0f}, 0.0f, true),
        fishAt(SHARK_NOSE + Vector2{0.0f, 0.6f * sight}),
    };
    CHECK(targetOf(fish).index == 1);

    fish[1].dead = true;
    CHECK(targetOf(fish).index == -1);
}

TEST_CASE("target selection ignores fish beyond sight range of the nose") {
    float sight = HUNTING.sight_range;
    std::vector<Fish> fish = {fishAt(SHARK_NOSE + Vector2{1.01f * sight, 0.0f})};
    CHECK(targetOf(fish).index == -1);

    fish[0] = fishAt(SHARK_NOSE + Vector2{0.99f * sight, 0.0f});
    CHECK(targetOf(fish).index == 0);
}

TEST_CASE("target selection with no fish gives no target") {
    CHECK(targetOf({}).index == -1);
}

namespace {

Hunger hungerAfter(float value, float time, float dt) {
    Shark s = sharkAt(SHARK_NOSE, 0.0f);
    s.hunger = {value, time};
    return sharkUpdateHunger(s, HUNTING, dt);
}

} // namespace

TEST_CASE("hunger time always grows by dt") {
    float dt = 0.25f;
    for (float time : {0.0f, 0.5f * HUNTING.eat_duration,
                       HUNTING.eat_duration, 2.0f * HUNTING.eat_duration})
        CHECK(hungerAfter(0.5f, time, dt).time == doctest::Approx(time + dt));
}

TEST_CASE("hunger value is unchanged up to the eat duration") {
    float dt = 0.5f;
    CHECK(hungerAfter(0.3f, 0.0f, dt).value == 0.3f);
    CHECK(hungerAfter(0.3f, HUNTING.eat_duration - 2 * dt, dt).value == 0.3f);
    CHECK(hungerAfter(0.3f, HUNTING.eat_duration - dt, dt).value == 0.3f);
}

TEST_CASE("hunger value grows by rate times dt after the eat duration") {
    float dt = 0.5f;
    float grown = 0.3f + HUNTING.hunger_rate * dt;
    CHECK(hungerAfter(0.3f, HUNTING.eat_duration, dt).value ==
          doctest::Approx(grown));
    CHECK(hungerAfter(0.3f, 3.0f * HUNTING.eat_duration, dt).value ==
          doctest::Approx(grown));
}

TEST_CASE("hunger value is clamped to [0, 1]") {
    float time = 2.0f * HUNTING.eat_duration;
    float dt = 0.5f;
    float step = HUNTING.hunger_rate * dt;
    CHECK(hungerAfter(1.0f - 0.5f * step, time, dt).value == 1.0f);
    CHECK(hungerAfter(1.0f, time, dt).value == 1.0f);
    CHECK(hungerAfter(-2.0f * step, time, dt).value == 0.0f);
}

namespace {

constexpr Hunger HUNGRY = {0.7f, 1.5f * HUNTING.eat_duration};

struct Meal {
    std::vector<Shark> sharks;
    std::vector<Fish> fish;
};

Meal mealReady(float distance, float bearing, Hunger hunger,
               float fish_phi = 0.0f) {
    Shark s = sharkAt(SHARK_NOSE, 0.0f);
    Vector2 relative_pos = Vector2Rotate(s.kin.heading, bearing) * distance;
    s.target = {0, relative_pos, distance};
    s.hunger = hunger;
    return {{s}, {fishAt(SHARK_NOSE + relative_pos, fish_phi)}};
}

void checkNothingEaten(Meal meal) {
    Meal before = meal;
    std::vector<Vector2> killed = killFish(meal.sharks, meal.fish, HUNTING);
    CHECK(killed.empty());
    CHECK_FALSE(meal.fish[0].dead);
    CHECK(meal.sharks[0].hunger.value == before.sharks[0].hunger.value);
    CHECK(meal.sharks[0].hunger.time == before.sharks[0].hunger.time);
}

} // namespace

TEST_CASE("a shark eats its target when close, aligned and past the eat "
          "duration") {
    for (float bearing : {0.9f * HUNTING.eat_heading_angle,
                          -0.9f * HUNTING.eat_heading_angle}) {
        Meal meal = mealReady(0.9f * HUNTING.eat_distance, bearing, HUNGRY);
        Vector2 fish_pos = meal.fish[0].kin.pos;
        std::vector<Vector2> killed = killFish(meal.sharks, meal.fish, HUNTING);
        REQUIRE(killed.size() == 1);
        CHECK(killed[0].x == fish_pos.x);
        CHECK(killed[0].y == fish_pos.y);
        CHECK(meal.fish[0].dead);
        CHECK(meal.sharks[0].hunger.value == 0.0f);
        CHECK(meal.sharks[0].hunger.time == 0.0f);
    }
}

TEST_CASE("a target at or beyond the eat distance is not eaten") {
    checkNothingEaten(mealReady(HUNTING.eat_distance, 0.0f, HUNGRY));
    checkNothingEaten(mealReady(1.1f * HUNTING.eat_distance, 0.0f, HUNGRY));
}

TEST_CASE("a target ahead is eaten whichever way it swims") {
    for (float fish_phi : {0.5f * PI, PI, -0.5f * PI}) {
        Meal meal =
            mealReady(0.5f * HUNTING.eat_distance, 0.0f, HUNGRY, fish_phi);
        CHECK(killFish(meal.sharks, meal.fish, HUNTING).size() == 1);
        CHECK(meal.fish[0].dead);
    }
}

TEST_CASE("a target outside the eat heading angle is not eaten") {
    float d = 0.5f * HUNTING.eat_distance;
    checkNothingEaten(mealReady(d, 1.1f * HUNTING.eat_heading_angle, HUNGRY));
    checkNothingEaten(mealReady(d, -1.1f * HUNTING.eat_heading_angle, HUNGRY));
}

TEST_CASE("a target is not eaten until the eat duration has passed") {
    float d = 0.5f * HUNTING.eat_distance;
    checkNothingEaten(mealReady(d, 0.0f, {0.7f, HUNTING.eat_duration}));
    checkNothingEaten(mealReady(d, 0.0f, {0.7f, 0.5f * HUNTING.eat_duration}));
}

TEST_CASE("a shark without a target eats nothing") {
    Meal meal = mealReady(0.5f * HUNTING.eat_distance, 0.0f, HUNGRY);
    meal.sharks[0].target.index = -1;
    checkNothingEaten(meal);
}
