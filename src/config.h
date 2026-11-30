#pragma once

#include "motion.h"
#include "simulation.h"
#include "world.h"

constexpr World WORLD = {WINDOW_WIDTH * METERS_PER_PIXEL,
                         WINDOW_HEIGHT * METERS_PER_PIXEL};

constexpr float GRID_CELL_SIZE = 1.0f; // [m]

constexpr float WALL_BUFFER_DIST = 3.0f; // [m]

constexpr SafetyParams SAFETY = {.wall_buffer_dist = WALL_BUFFER_DIST,
                                 .safety_margin = 0.1f};

constexpr HuntingParams SHARK_HUNTING = {.sight_range = 8.0f,
                                         .hunger_rate = 0.05f,
                                         .eat_distance = 0.3f,
                                         .eat_duration = 5.0f,
                                         .eat_heading_angle = 45.0f * DEG2RAD};

constexpr float SHARK_LENGTH = 3.0f;

constexpr float SHARK_HALF_SPAN_AT_PECTORAL_TIPS = 0.2f * SHARK_LENGTH;

constexpr MotionParams SHARK_MOTION = {.v_min = 0.8f,
                                       .v_cruise = 1.0f,
                                       .v_max = 2.5f,
                                       .r_max = 1.3f,
                                       .T_v = 1.0f,
                                       .T_r = 0.2f,
                                       .K_phi = 4.0f,
                                       .tau = 0.6f,
                                       .wall_clearance =
                                           SHARK_HALF_SPAN_AT_PECTORAL_TIPS};

constexpr float SHARK_TURN_RADIUS_AT_V_MAX =
    SHARK_MOTION.v_max / SHARK_MOTION.r_max;

constexpr float W_WALLS = 5.0f; // [m/s^2]
constexpr float T_CRUISE = 0.5f; // [s]

constexpr FishSteeringParams FISH_STEERING = {
    .sight_range = 0.7f,
    .comfort_range = 0.3f,
    .flee_range = 3.5f,
    .escape_range = 1.2 * SHARK_TURN_RADIUS_AT_V_MAX,
    .break_angle = 50.0f * DEG2RAD,
    .wall_buffer_dist = WALL_BUFFER_DIST,
    .w_walls = W_WALLS,
    .w_separation = 1.5f,
    .w_coherence = 1.0f,
    .w_flee = 3.0f,
    .T_align = 0.3f,
    .T_cruise = T_CRUISE};

constexpr SharkSteeringParams SHARK_STEERING = {
    .sight_range = SHARK_HUNTING.sight_range,
    .comfort_range = 6.0f,
    .wall_buffer_dist = 1.5f,
    .w_walls = W_WALLS,
    .w_separation = 4.0f,
    .w_chase = 3.0f,
    .T_cruise = T_CRUISE};
