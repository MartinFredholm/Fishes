#include "simulation.h"
#include "raymath.h"

Grid::Grid(World world, float cell_size)
    : cell_size(cell_size), gx((int)(world.width / cell_size) + 1),
      gy((int)(world.height / cell_size) + 1), cell_start(gx * gy + 1),
      fill(gx * gy) {}

void Grid::build(const std::vector<Fish> &fish) {
    std::fill(cell_start.begin(), cell_start.end(), 0);
    fish_by_cell.resize(fish.size());
    for (const Fish &f : fish)
        cell_start[cy(f.kin.pos.y) * gx + cx(f.kin.pos.x) + 1]++;
    for (int c = 0; c < gx * gy; ++c)
        cell_start[c + 1] += cell_start[c];
    std::copy(cell_start.begin(), cell_start.end() - 1, fill.begin());
    for (int i = 0; i < (int)fish.size(); ++i) {
        const Vector2 &p = fish[i].kin.pos;
        fish_by_cell[fill[cy(p.y) * gx + cx(p.x)]++] = i;
    }
}

Target sharkGetTarget(int i, const std::vector<Shark> &sharks,
                      const std::vector<Fish> &fish, const Grid &grid,
                      const HuntingParams &params) {
    const Kinematics &self = sharks[i].kin;
    int closest = -1;
    float closest_distance = params.sight_range;
    Vector2 closest_relative_pos = {0.0f, 0.0f};
    grid.forFishInCellsAround(self.pos, params.sight_range, [&](int f) {
        if (fish[f].dead) {
            return;
        }
        const Kinematics &candidate = fish[f].kin;
        Vector2 candidate_relative_pos = candidate.pos - self.pos;
        float distance = Vector2Length(candidate_relative_pos);
        if (distance < closest_distance && distance < params.sight_range) {
            closest = f;
            closest_distance = distance;
            closest_relative_pos = candidate_relative_pos;
        }
    });
    return {closest, closest_relative_pos, closest_distance};
}

Hunger sharkUpdateHunger(const Shark &shark, const HuntingParams &params,
                         float dt) {
    Hunger hunger;
    hunger.time = shark.hunger.time + dt;
    hunger.value = shark.hunger.value;
    if (hunger.time > params.eat_duration) {
        hunger.value = Clamp(hunger.value + params.hunger_rate * dt, 0, 1);
    }
    return hunger;
}

std::vector<Vector2> killFish(std::vector<Shark> &sharks,
                              std::vector<Fish> &fish,
                              const HuntingParams &params) {
    std::vector<Vector2> killed;
    for (Shark &s : sharks) {
        if (s.target.index < 0) {
            continue;
        }
        Fish &target = fish[s.target.index];
        if ((s.target.distance < params.eat_distance) &&
            (std::abs(Vector2Angle(s.kin.heading, target.kin.heading)) <
             params.eat_heading_angle) &&
            (s.hunger.time > params.eat_duration)) {
            target.dead = true;
            killed.push_back(target.kin.pos);
            s.hunger.value = 0.0;
            s.hunger.time = 0.0;
        }
    }
    return killed;
}
