#pragma once

#include "world.h"

struct LayoutParams {
    float default_scale; // [m/pt]
    float fish_density;  // [fish/m^2]
    int fish_cap;
    int shark_ratio; // [fish per shark]
};

struct ScreenLayout {
    float scale; // [m/pt]
    World world;
    int fish_count;
    int shark_count;
};

ScreenLayout screenLayout(float screen_width, float screen_height,
                          const LayoutParams &params);

ScreenLayout thumbnailLayout(float main_width, float main_height,
                             float thumbnail_width, float thumbnail_height,
                             const LayoutParams &params);

World worldForWindow(float window_width, float window_height, float scale);

LayoutParams layoutReachingFishCap(float screen_width, float screen_height,
                                   const LayoutParams &params);
