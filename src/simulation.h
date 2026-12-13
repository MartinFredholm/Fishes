#pragma once

#include "kinematics.h"
#include "motion.h"
#include "raylib.h"
#include "shark_avoidance.h"
#include "shark_body.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Fish {
    Kinematics kin;
    bool dead;
    float tail_phase;
    Color color;
};

struct Target {
    int index;
    Vector2 relative_pos;
    float distance;
};

struct Hunger {
    float value;
    float time;
};

struct HuntingParams {
    float sight_range;       // [m] from the shark's nose
    float hunger_rate;       // [1/s]
    float eat_distance;      // [m]
    float eat_duration;      // [s]
    float eat_heading_angle; // [rad]
};

struct SafetyParams {
    float wall_buffer_dist; // [m]
    float safety_margin;    // [m]
};

struct FishSteeringParams {
    float sight_range;      // [m]
    float comfort_range;    // [m]
    float flee_range;       // [m] from the nearest point on a body line
    float escape_range;     // [m]
    float break_angle;      // [rad] from the shark's heading
    float wall_buffer_dist; // [m]
    float w_walls;          // [m/s^2]
    float w_separation;     // [m/s^2]
    float w_coherence;      // [1/s^2]
    float w_flee;           // [m/s^2]
    float w_align;          // [1/s]
    float T_cruise;         // [s]
};

struct SharkSteeringParams {
    float sight_range;      // [m]
    float comfort_range;    // [m] from the nose to another shark's body line
    float wall_buffer_dist; // [m]
    float wall_fade_angle;  // [rad] away from parallel to the wall
    float w_walls;          // [m/s^2]
    float w_separation;     // [m/s^2]
    float w_chase;          // [m/s^2]
    float T_cruise;         // [s]
};

struct Shark {
    Kinematics kin;
    Target target{-1, {0, 0}, 0};
    Hunger hunger;
    SharkBody body;
};

struct Grid {
    Grid(World world, float cell_size);

    void build(const std::vector<Fish> &fish);

    template <class F>
    void forFishInCellsAround(Vector2 p, float radius, F &&f) const {
        int cell_reach = (int)std::ceil(radius / cell_size);
        int x0 = cx(p.x), y0 = cy(p.y);
        for (int y = std::max(y0 - cell_reach, 0);
             y <= std::min(y0 + cell_reach, gy - 1); ++y)
            for (int x = std::max(x0 - cell_reach, 0);
                 x <= std::min(x0 + cell_reach, gx - 1); ++x)
                for (int k = cell_start[y * gx + x];
                     k < cell_start[y * gx + x + 1]; ++k)
                    f(fish_by_cell[k]);
    }

    float cell_size;
    int gx;
    int gy;
    std::vector<int> cell_start;
    std::vector<int> fill;
    std::vector<int> fish_by_cell;

  private:
    int cx(float x) const {
        return std::clamp((int)(x / cell_size), 0, gx - 1);
    }
    int cy(float y) const {
        return std::clamp((int)(y / cell_size), 0, gy - 1);
    }
};

Vector2 unweightedWallRepulsion(Vector2 pos, float wall_clearance,
                                float wall_buffer_dist, World world);

Vector2 headingFadedWallRepulsion(const Kinematics &kin, float wall_clearance,
                                  float wall_buffer_dist, float fade_angle,
                                  World world);

Vector2 desiredFishAcceleration(int i, const std::vector<Shark> &sharks,
                                const std::vector<Fish> &fish,
                                const MotionParams &motion, const Grid &grid,
                                const FishSteeringParams &params, World world);

Vector2 desiredSharkAcceleration(int i, const std::vector<Shark> &sharks,
                                 const MotionParams &motion,
                                 const SharkSteeringParams &params,
                                 World world);

std::vector<OtherShark> otherSharks(int i, const std::vector<Shark> &sharks);

Target sharkGetTarget(int i, const std::vector<Shark> &sharks,
                      const std::vector<Fish> &fish, const Grid &grid,
                      const HuntingParams &params);

Hunger sharkUpdateHunger(const Shark &shark, const HuntingParams &params,
                         float dt);

std::vector<Vector2> killFish(std::vector<Shark> &sharks,
                              std::vector<Fish> &fish,
                              const HuntingParams &params);

Commands getCommands(const Vector2 &a_des_world, const Kinematics &kin,
                     const MotionParams &params);

Commands safetyFilter(Commands cmd, const Kinematics &kin,
                      const MotionParams &motion, const SafetyParams &safety,
                      World world);

void keepInside(World world, std::vector<Fish> &fish,
                std::vector<Shark> &sharks, const MotionParams &fish_motion,
                const MotionParams &shark_motion);
