#include "doctest/doctest.h"

#include "simulation.h"
#include "test_support.h"
#include <random>
#include <vector>

namespace {

constexpr int FISH_PER_WORLD = 400;
constexpr int RANDOM_QUERIES = 20;

struct GridCase {
    World world;
    float cell_size;
};

std::vector<Fish> fishInside(World world, std::mt19937 &rng) {
    std::uniform_real_distribution<float> x(0.0f, world.width);
    std::uniform_real_distribution<float> y(0.0f, world.height);
    std::vector<Fish> fish(FISH_PER_WORLD);
    for (Fish &f : fish)
        f.kin.pos = {x(rng), y(rng)};
    fish.push_back({});
    fish.back().kin.pos = {0.0f, 0.0f};
    fish.push_back({});
    fish.back().kin.pos = {world.width, world.height};
    fish.push_back({});
    fish.back().kin.pos = {world.width, 0.0f};
    fish.push_back({});
    fish.back().kin.pos = {0.0f, world.height};
    return fish;
}

std::vector<Vector2> queryPoints(World world, std::mt19937 &rng) {
    float w = world.width, h = world.height;
    std::vector<Vector2> points = {
        {0.0f, 0.0f},     {w, 0.0f},     {0.0f, h},         {w, h},
        {w / 2, 0.0f},    {w / 2, h},    {0.0f, h / 2},     {w, h / 2},
        {w / 2, h / 2},   {0.01f * w, 0.99f * h}, {0.99f * w, 0.01f * h}};
    std::uniform_real_distribution<float> x(0.0f, w);
    std::uniform_real_distribution<float> y(0.0f, h);
    for (int k = 0; k < RANDOM_QUERIES; ++k)
        points.push_back({x(rng), y(rng)});
    return points;
}

std::vector<float> radii(World world, float cell_size) {
    float larger_than_world = 2.0f * (world.width + world.height);
    return {0.0f,           0.1f * cell_size, 0.5f * cell_size, cell_size,
            1.7f * cell_size, 3.0f * cell_size, larger_than_world};
}

} // namespace

TEST_SUITE("grid") {

TEST_CASE("the grid visits every fish within the radius exactly once") {
    const std::vector<GridCase> cases = {
        {{30.0f, 16.0f}, 1.0f},  {{30.0f, 16.0f}, 0.7f},
        {{7.3f, 4.1f}, 2.5f},    {{10.0f, 25.0f}, 0.37f},
        {{3.0f, 3.0f}, 1.0f},    {{5.0f, 2.0f}, 8.0f},
    };
    std::mt19937 rng(1);
    for (const GridCase &c : cases) {
        CAPTURE(c.world.width);
        CAPTURE(c.world.height);
        CAPTURE(c.cell_size);
        std::vector<Fish> fish = fishInside(c.world, rng);
        Grid grid(c.world, c.cell_size);
        grid.build(fish);
        for (Vector2 p : queryPoints(c.world, rng))
            for (float r : radii(c.world, c.cell_size)) {
                CAPTURE(p.x);
                CAPTURE(p.y);
                CAPTURE(r);
                std::vector<int> visits(fish.size(), 0);
                grid.forFishInCellsAround(p, r, [&](int i) { visits[i]++; });
                for (int i = 0; i < (int)fish.size(); ++i)
                    if (dist(fish[i].kin.pos, p) <= r) {
                        CAPTURE(i);
                        REQUIRE(visits[i] == 1);
                    }
            }
    }
}

TEST_CASE("rebuilding the grid forgets the fish of the previous build") {
    World world{6.0f, 4.0f};
    Grid grid(world, 1.0f);
    std::vector<Fish> before(3);
    before[0].kin.pos = {0.5f, 0.5f};
    before[1].kin.pos = {5.5f, 3.5f};
    before[2].kin.pos = {3.0f, 2.0f};
    grid.build(before);

    std::vector<Fish> after(1);
    after[0].kin.pos = {5.5f, 3.5f};
    grid.build(after);

    std::vector<int> visited;
    grid.forFishInCellsAround({3.0f, 2.0f}, 10.0f,
                              [&](int i) { visited.push_back(i); });
    CHECK(visited == std::vector<int>{0});
}

}
