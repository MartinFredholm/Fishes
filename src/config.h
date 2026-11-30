#pragma once

#include "motion.h"
#include "world.h"

constexpr World WORLD = {WINDOW_WIDTH * METERS_PER_PIXEL,
                         WINDOW_HEIGHT * METERS_PER_PIXEL};

constexpr float GRID_CELL_SIZE = 1.0f; // [m]
