#include "screen_layout.h"

#include <cmath>

static int sharkCount(int fish_count, int shark_ratio) {
    return (fish_count + shark_ratio - 1) / shark_ratio;
}

ScreenLayout screenLayout(float screen_width, float screen_height,
                          const LayoutParams &params) {
    float screen_area = screen_width * screen_height; // [pt^2]
    float scale = params.default_scale;
    float fish_at_default_scale =
        screen_area * scale * scale * params.fish_density;

    int fish_count;
    if (fish_at_default_scale > params.fish_cap) {
        fish_count = params.fish_cap;
        float capped_world_area = params.fish_cap / params.fish_density;
        scale = std::sqrt(capped_world_area / screen_area);
    } else {
        fish_count = (int)std::lround(fish_at_default_scale);
    }
    return {scale, worldForWindow(screen_width, screen_height, scale),
            fish_count, sharkCount(fish_count, params.shark_ratio)};
}

ScreenLayout thumbnailLayout(float main_width, float main_height,
                             float thumbnail_width, float thumbnail_height,
                             const LayoutParams &params) {
    ScreenLayout main = screenLayout(main_width, main_height, params);
    float main_world_area = main.world.width * main.world.height; // [m^2]
    float thumbnail_area = thumbnail_width * thumbnail_height;   // [pt^2]
    float scale = std::sqrt(main_world_area / thumbnail_area);
    return {scale, worldForWindow(thumbnail_width, thumbnail_height, scale),
            main.fish_count, main.shark_count};
}

World worldForWindow(float window_width, float window_height, float scale) {
    return {window_width * scale, window_height * scale};
}

LayoutParams layoutReachingFishCap(float screen_width, float screen_height,
                                   const LayoutParams &params) {
    constexpr float SCALE_BEYOND_CAP_POINT = 2.0f;
    float screen_area = screen_width * screen_height; // [pt^2]
    float cap_point_scale =
        std::sqrt(params.fish_cap / (params.fish_density * screen_area));
    LayoutParams reaching = params;
    reaching.default_scale = SCALE_BEYOND_CAP_POINT * cap_point_scale;
    return reaching;
}
