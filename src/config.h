#pragma once

#include "motion.h"
#include "simulation.h"
#include "world.h"

constexpr World WORLD = {WINDOW_WIDTH * METERS_PER_PIXEL,
                         WINDOW_HEIGHT * METERS_PER_PIXEL};

constexpr float GRID_CELL_SIZE = 1.0f; // [m]

constexpr HuntingParams SHARK_HUNTING = {.sight_range = 8.0f,
                                         .hunger_rate = 0.05f,
                                         .eat_distance = 0.3f,
                                         .eat_duration = 5.0f,
                                         .eat_heading_angle = 45.0f * DEG2RAD};
