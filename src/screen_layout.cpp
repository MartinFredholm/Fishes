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
