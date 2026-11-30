#pragma once

#include "drawing.h"
#include "parameter_set.h"
#include "simulation.h"
#include "world.h"
#include <string>
#include <vector>

struct SimulationState {
    std::vector<Fish> fish;
    std::vector<Shark> sharks;
    std::vector<BloodCloud> blood_clouds;
    Grid grid;
    std::vector<Fish> next_fish;
    std::vector<Shark> next_sharks;
};

SimulationState spawnSimulation(World world, int fish_count, int shark_count,
                                const ParameterSet &params, float spawn_margin,
                                float grid_cell_size);

void resizeWorld(SimulationState &state, World world,
                 const ParameterSet &params, float grid_cell_size);

void stepFrame(SimulationState &state, const ParameterSet &params,
               World world, const ViewParams &view, const Seabed &seabed,
               const std::vector<std::string> &overlay_lines, float dt);
