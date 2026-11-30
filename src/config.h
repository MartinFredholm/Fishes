#pragma once

#include "drawing.h"
#include "motion.h"
#include "parameter_set.h"
#include "raylib.h"
#include "screen_layout.h"
#include "shark_body.h"
#include "simulation.h"

constexpr LayoutParams LAYOUT = {.default_scale = 0.02f,
                                 .fish_density = 8.5f,
                                 .fish_cap = 9000,
                                 .shark_ratio = 3000};

constexpr int STARTUP_WINDOW_WIDTH = 1200; // [pt]
constexpr int STARTUP_WINDOW_HEIGHT = 750; // [pt]
constexpr int MIN_WINDOW_WIDTH = 600;      // [pt]
constexpr int MIN_WINDOW_HEIGHT = 400;     // [pt]
constexpr float FULLSCREEN_TIMEOUT = 2.0f;  // [s]
constexpr float CURSOR_HIDE_DELAY = 2.0f;   // [s]

constexpr float SPAWN_MARGIN = 1.0f;   // [m]
constexpr float MAX_DT = 1.0f / 30.0f;   // [s]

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

constexpr float SHARK_AVOID_HORIZON = 4.0f;      // [s]
constexpr float SHARK_AVOID_MARGIN = 1.6f;       // [m]
constexpr float SHARK_AVOID_DT = 1.0f / 30.0f;   // [s]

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

constexpr MotionParams FISH_MOTION = {.v_min = 0.4f,
                                      .v_cruise = 0.6f,
                                      .v_max = 1.5f,
                                      .r_max = 6.0f,
                                      .T_v = 0.12f,
                                      .T_r = 0.08f,
                                      .K_phi = 5.0f,
                                      .tau = 0.3f,
                                      .wall_clearance = 0.0f};

constexpr BodyParams SHARK_BODY = {.length = SHARK_LENGTH,
                                   .node_count = 24,
                                   .wave_amplitude = 0.1f,
                                   .wave_number = 5.3f,
                                   .strouhal = 0.3f,
                                   .length_passes = 1,
                                   .front_stiff_s = 0.35f,
                                   .glide_full_yaw_rate = 0.8f,
                                   .glide_time_constant = 1.0f};

constexpr FishLookParams FISH_LOOK = {.length = 0.25f,
                                      .width = 0.05f,
                                      .hue = 210.0f,
                                      .hue_jitter = 10.0f,
                                      .saturation_min = 0.75f,
                                      .saturation_max = 1.0f,
                                      .value_min = 0.7f,
                                      .value_max = 0.95f,
                                      .wave_amplitude = 0.1f,
                                      .wave_number = 5.3f,
                                      .tail_beat_rate = 0.2f};

constexpr SharkLookParams SHARK_LOOK = {
    .color = {76, 77, 78, 255},
    .shadow_color = {48, 49, 50, 255},
    .marking_color = {40, 41, 42, 255},
    .seam_width = 0.02f,
    .head_shade_blend = 0.15f * SHARK_LENGTH,
    .light_direction = {0.5f, -0.3f, 0.8f}};

constexpr BloodParams BLOOD = {.color = {190, 15, 25, 255},
                               .puff_alpha = 0.25f,
                               .lifetime = 4.0f,
                               .spread_time = 1.0f,
                               .spread = 0.35f,
                               .puff_radius_start = 0.06f,
                               .puff_radius_end = 0.3f};

constexpr SeabedParams SEABED = {.sand_color = {12, 16, 22, 255},
                                 .ripple_wavelength = 0.45f,
                                 .ripple_angle = 45.0f * DEG2RAD,
                                 .ripple_bend = 30.0f,
                                 .ripple_stoss = 0.75f,
                                 .bend_downsample = 16,
                                 .ripple_contrast = 0.1f,
                                 .mottle = 0.12f,
                                 .grain = 0.03f,
                                 .bend_scale = 2.0f,
                                 .mottle_scale = 4.0f,
                                 .caustic_cell_size = 2.0f,
                                 .caustic_drift = 0.25f,
                                 .caustic_strength = 0.045f,
                                 .caustic_color = {200, 225, 255, 255}};

constexpr ParameterSet DEFAULT_PARAMETERS = {.fish_motion = FISH_MOTION,
                                             .shark_motion = SHARK_MOTION,
                                             .fish_steering = FISH_STEERING,
                                             .shark_steering = SHARK_STEERING,
                                             .safety = SAFETY,
                                             .shark_hunting = SHARK_HUNTING,
                                             .shark_body = SHARK_BODY,
                                             .fish_look = FISH_LOOK,
                                             .shark_look = SHARK_LOOK,
                                             .blood = BLOOD};
