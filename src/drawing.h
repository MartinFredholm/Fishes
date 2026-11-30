#pragma once

#include "kinematics.h"
#include "raylib.h"
#include "shark_body.h"
#include "world.h"
#include <array>
#include <string>
#include <vector>

constexpr int BLOOD_PUFFS = 10;
constexpr int SHARK_SHADE_STEPS_PER_SIDE = 6;

struct ViewParams {
    int window_width;       // [px]
    int window_height;      // [px]
    float meters_per_pixel; // [m/px]
};

constexpr World worldSize(const ViewParams &view) {
    return {view.window_width * view.meters_per_pixel,
            view.window_height * view.meters_per_pixel};
}

// Tail wave h(s) = A·L·s²·sin(k·s − phase), s from 0 at the nose to 1 at the
// tail tip. A and k as for the shark body wave. The tail-beat rate is the
// Strouhal number St = f·(2·A·L)/v, dimensionless.
struct FishLookParams {
    float length;         // [m]
    float width;          // [m]
    float hue;            // [deg]
    float hue_jitter;     // [deg]
    float saturation_min;
    float saturation_max;
    float value_min;
    float value_max;
    float wave_amplitude; // A
    float wave_number;    // k
    float tail_beat_rate; // St
};

struct SharkLookParams {
    Color color;
    Color shadow_color;
    Color marking_color;
    float seam_width;       // [m]
    float head_shade_blend; // [m]
    // Toward the light; x right and y down on screen, z toward the viewer.
    Vector3 light_direction;
};

struct BloodParams {
    Color color;
    float puff_alpha;
    float lifetime;          // [s]
    float spread_time;       // [s]
    float spread;            // [m]
    float puff_radius_start; // [m]
    float puff_radius_end;   // [m]
};

struct WarningOverlayParams {
    int font_size;     // [px]
    int margin;        // [px]
    int padding;       // [px]
    int line_spacing;  // [px]
    Color text_color;
    Color background;
};

struct SeabedParams {
    Color sand_color;
    float ripple_wavelength; // [m]
    // Direction the ripples advance in, from +x toward +y (screen down).
    float ripple_angle; // [rad]
    float ripple_bend;  // [rad per unit of noise]
    // Fraction of a ripple wavelength on the gentle up-current slope.
    float ripple_stoss;
    // Drawn at 1/bend_downsample resolution so the crests bend without
    // jitter.
    int bend_downsample;
    // Brightness factors applied to sand_color.
    float ripple_contrast;
    float mottle;
    float grain;
    float bend_scale;        // [Perlin periods per window width]
    float mottle_scale;      // [Perlin periods per window width]
    float caustic_cell_size; // [m]
    float caustic_drift;     // [rad/s]
    float caustic_strength;  // [fraction of full white]
    Color caustic_color;
};

struct BloodPuff {
    Vector2 direction;
    float spread_scale;
    float radius_scale;
};

struct BloodCloud {
    Vector2 pos;
    float age; // [s]
    std::array<BloodPuff, BLOOD_PUFFS> puffs;
};

struct Seabed {
    Texture2D sand;
    Shader caustics;
    int time_loc;
};

float randomUniform(float lo, float hi);

float advanceTailPhase(float phase, float v, float dt,
                       const FishLookParams &look);

Color randomFishColor(const FishLookParams &look);

void drawFish(const Kinematics &kin, float tail_phase, Color color,
              const FishLookParams &look, const ViewParams &view);

void drawShark(const SharkBody &body, float length,
               const SharkLookParams &look, const ViewParams &view);

BloodCloud spawnBloodCloud(Vector2 pos);

void ageBloodClouds(std::vector<BloodCloud> &clouds, float dt,
                    const BloodParams &blood);

void drawBloodCloud(const BloodCloud &cloud, const BloodParams &blood,
                    const ViewParams &view);

void drawWarningOverlay(const std::vector<std::string> &lines,
                        const WarningOverlayParams &overlay);

Seabed loadSeabed(const SeabedParams &params, const ViewParams &view);

void unloadSeabed(const Seabed &seabed);

void drawSeabed(const Seabed &seabed, const ViewParams &view);

// Shapes drawn until EndShaderMode() get the caustic light added to their
// colour; the shader ignores textures, so use it for untextured shapes only.
void beginCausticLight(const Seabed &seabed, float time);
