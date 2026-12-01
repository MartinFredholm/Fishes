#include "doctest/doctest.h"

#include "screen_layout.h"
#include <cmath>

namespace {

constexpr LayoutParams LAYOUT = {.default_scale = 0.05f,
                                 .fish_density = 2.0f,
                                 .fish_cap = 1000,
                                 .shark_ratio = 300};

constexpr float ASPECT = 16.0f / 10.0f;
constexpr float RELATIVE_TOLERANCE = 1e-3f;

struct Screen {
    float width;  // [pt]
    float height; // [pt]
};

float capPointArea(const LayoutParams &params) {
    return params.fish_cap /
           (params.fish_density * params.default_scale * params.default_scale);
}

Screen screenOfArea(float area, float aspect = ASPECT) {
    float height = std::sqrt(area / aspect);
    return {aspect * height, height};
}

ScreenLayout layoutOf(Screen screen, const LayoutParams &params = LAYOUT) {
    return screenLayout(screen.width, screen.height, params);
}

float relativeDifference(float a, float b) { return std::fabs(a - b) / b; }

} // namespace

TEST_CASE("below the fish cap the world is the screen at the default scale") {
    Screen screen = screenOfArea(0.5f * capPointArea(LAYOUT));
    ScreenLayout layout = layoutOf(screen);

    CHECK(layout.scale == LAYOUT.default_scale);
    CHECK(layout.world.width ==
          doctest::Approx(screen.width * LAYOUT.default_scale));
    CHECK(layout.world.height ==
          doctest::Approx(screen.height * LAYOUT.default_scale));
    float world_area = screen.width * screen.height * LAYOUT.default_scale *
                       LAYOUT.default_scale;
    CHECK(layout.fish_count == std::lround(world_area * LAYOUT.fish_density));
}

TEST_CASE("below the fish cap the fish count rounds to the nearest integer") {
    constexpr int WHOLE_FISH = 400;
    float area_per_fish = 1.0f / (LAYOUT.fish_density * LAYOUT.default_scale *
                                  LAYOUT.default_scale);
    float height = 200.0f;

    float width_for_fraction_below_half =
        (WHOLE_FISH + 0.4f) * area_per_fish / height;
    CHECK(screenLayout(width_for_fraction_below_half, height, LAYOUT)
              .fish_count == WHOLE_FISH);

    float width_for_fraction_above_half =
        (WHOLE_FISH + 0.6f) * area_per_fish / height;
    CHECK(screenLayout(width_for_fraction_above_half, height, LAYOUT)
              .fish_count == WHOLE_FISH + 1);
}

TEST_CASE("above the fish cap the fish cap's area fills the world at a "
          "smaller scale") {
    ScreenLayout layout = layoutOf(screenOfArea(4.0f * capPointArea(LAYOUT)));

    CHECK(layout.fish_count == LAYOUT.fish_cap);
    float world_area = layout.world.width * layout.world.height;
    CHECK(relativeDifference(world_area,
                             LAYOUT.fish_cap / LAYOUT.fish_density) <
          RELATIVE_TOLERANCE);
    CHECK(layout.scale < LAYOUT.default_scale);
}

TEST_CASE("the world has the screen's aspect ratio") {
    for (float aspect : {ASPECT, 1.0f, 21.0f / 9.0f, 3.0f / 4.0f})
        for (float area_factor : {0.5f, 4.0f}) {
            CAPTURE(aspect);
            CAPTURE(area_factor);
            ScreenLayout layout = layoutOf(
                screenOfArea(area_factor * capPointArea(LAYOUT), aspect));
            CHECK(relativeDifference(layout.world.width / layout.world.height,
                                     aspect) < RELATIVE_TOLERANCE);
        }
}

TEST_CASE("a growing screen never loses fish and never grows the scale") {
    constexpr int STEPS = 400;
    constexpr float SMALLEST_AREA_FACTOR = 0.01f;
    constexpr float LARGEST_AREA_FACTOR = 20.0f;
    float growth = std::pow(LARGEST_AREA_FACTOR / SMALLEST_AREA_FACTOR,
                            1.0f / STEPS);

    float area = SMALLEST_AREA_FACTOR * capPointArea(LAYOUT);
    ScreenLayout previous = layoutOf(screenOfArea(area));
    for (int i = 0; i < STEPS; ++i) {
        area *= growth;
        ScreenLayout next = layoutOf(screenOfArea(area));
        CAPTURE(area);
        CHECK(next.fish_count >= previous.fish_count);
        CHECK(next.scale <= previous.scale);
        previous = next;
    }
}

TEST_CASE("the scale is continuous where the fish cap is reached") {
    constexpr float SIDE_STEP = 1e-3f;
    float cap_area = capPointArea(LAYOUT);
    ScreenLayout just_below = layoutOf(screenOfArea(cap_area * (1 - SIDE_STEP)));
    ScreenLayout just_above = layoutOf(screenOfArea(cap_area * (1 + SIDE_STEP)));

    CHECK(relativeDifference(just_above.scale, just_below.scale) <
          RELATIVE_TOLERANCE);
}

TEST_CASE("the shark count is the fish count over the shark ratio, rounded "
          "up") {
    struct Case {
        int fish;
        int sharks;
    };
    int ratio = LAYOUT.shark_ratio;
    for (Case c : {Case{3 * ratio, 3}, Case{3 * ratio + 1, 4},
                   Case{ratio - 1, 1}}) {
        CAPTURE(c.fish);
        LayoutParams params = LAYOUT;
        params.fish_cap = c.fish;
        ScreenLayout at_cap =
            layoutOf(screenOfArea(4.0f * capPointArea(params)), params);
        REQUIRE(at_cap.fish_count == c.fish);
        CHECK(at_cap.shark_count == c.sharks);
    }

    LayoutParams roomy = LAYOUT;
    roomy.fish_cap = 10 * ratio;
    float area_per_fish = 1.0f / (roomy.fish_density * roomy.default_scale *
                                  roomy.default_scale);
    float height = 200.0f;
    ScreenLayout below_cap =
        screenLayout((ratio + 1) * area_per_fish / height, height, roomy);
    REQUIRE(below_cap.fish_count == ratio + 1);
    CHECK(below_cap.shark_count == 2);
}

TEST_CASE("the world for a window is the window size times the scale") {
    constexpr float SCALE = 0.03f;
    World world = worldForWindow(800.0f, 450.0f, SCALE);
    CHECK(world.width == doctest::Approx(800.0f * SCALE));
    CHECK(world.height == doctest::Approx(450.0f * SCALE));
}

TEST_CASE("the layout for reaching the fish cap reaches it on any screen and "
          "keeps the fish density, cap and shark ratio") {
    for (float area_factor : {0.01f, 0.5f, 1.0f, 4.0f})
        for (float aspect : {ASPECT, 21.0f / 9.0f, 3.0f / 4.0f}) {
            CAPTURE(area_factor);
            CAPTURE(aspect);
            Screen screen =
                screenOfArea(area_factor * capPointArea(LAYOUT), aspect);
            LayoutParams reaching =
                layoutReachingFishCap(screen.width, screen.height, LAYOUT);

            CHECK(layoutOf(screen, reaching).fish_count == LAYOUT.fish_cap);
            CHECK(reaching.fish_density == LAYOUT.fish_density);
            CHECK(reaching.fish_cap == LAYOUT.fish_cap);
            CHECK(reaching.shark_ratio == LAYOUT.shark_ratio);
        }
}

TEST_CASE("the thumbnail layout is the main display's layout in the "
          "thumbnail's aspect ratio") {
    constexpr float THUMBNAIL_AREA = 143.0f * 80.0f; // [pt^2]
    constexpr float TOLERANCE = 1e-4f;
    for (float main_area_factor : {0.3f, 0.9f, 4.0f})
        for (float thumbnail_aspect :
             {0.5f * ASPECT, ASPECT, 2.0f * ASPECT, 1.0f}) {
            CAPTURE(main_area_factor);
            CAPTURE(thumbnail_aspect);
            Screen main = screenOfArea(main_area_factor * capPointArea(LAYOUT));
            Screen thumbnail = screenOfArea(THUMBNAIL_AREA, thumbnail_aspect);
            ScreenLayout full = layoutOf(main);
            ScreenLayout layout =
                thumbnailLayout(main.width, main.height, thumbnail.width,
                                thumbnail.height, LAYOUT);

            CHECK(layout.fish_count == full.fish_count);
            CHECK(layout.shark_count == full.shark_count);
            CHECK(relativeDifference(layout.world.width * layout.world.height,
                                     full.world.width * full.world.height) <
                  TOLERANCE);
            CHECK(relativeDifference(layout.world.width / layout.world.height,
                                     thumbnail.width / thumbnail.height) <
                  TOLERANCE);
            CHECK(relativeDifference(layout.scale,
                                     layout.world.width / thumbnail.width) <
                  TOLERANCE);
        }
}
