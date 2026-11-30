#include "drawing.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

float randomUniform(float lo, float hi) {
    constexpr int RESOLUTION = 1 << 20;
    return lo + (hi - lo) * (float)GetRandomValue(0, RESOLUTION) / RESOLUTION;
}

float advanceTailPhase(float phase, float v, float dt,
                       const FishLookParams &look) {
    float omega = 2 * PI * look.tail_beat_rate * v /
                  (2 * look.wave_amplitude * look.length);
    return std::fmod(phase + omega * dt, 2 * PI);
}

Color randomFishColor(const FishLookParams &look) {
    return ColorFromHSV(look.hue + randomUniform(-look.hue_jitter, look.hue_jitter),
                        randomUniform(look.saturation_min, look.saturation_max),
                        randomUniform(look.value_min, look.value_max));
}

static float noiseAt(const Image &noise, int x, int y) {
    return ((Color *)noise.data)[y * noise.width + x].r / 255.0f - 0.5f;
}

static float rippleShade(float phase, float stoss) {
    float f = phase / (2 * PI) - std::floor(phase / (2 * PI));
    if (f < stoss)
        return f / stoss - 0.5f;
    float lee = (f - stoss) / (1 - stoss);
    return 0.5f * std::cos(PI * lee);
}

static Texture2D makeSandTexture(int width, int height,
                                 const SeabedParams &params,
                                 const ViewParams &view) {
    Image bend = GenImagePerlinNoise(width / params.bend_downsample,
                                     height / params.bend_downsample, 0, 0,
                                     params.bend_scale);
    ImageResize(&bend, width, height);
    Image mottle =
        GenImagePerlinNoise(width, height, width, height, params.mottle_scale);
    Image sand = GenImageColor(width, height, params.sand_color);
    float pixels_per_meter = width / worldSize(view).width;
    float wave_number =
        2 * PI / (params.ripple_wavelength * pixels_per_meter);
    Vector2 advance = {std::cos(params.ripple_angle),
                       std::sin(params.ripple_angle)};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            float phase = wave_number * (advance.x * x + advance.y * y) +
                          params.ripple_bend * noiseAt(bend, x, y);
            float brightness =
                1.0f +
                params.ripple_contrast * rippleShade(phase, params.ripple_stoss) +
                params.mottle * 2 * noiseAt(mottle, x, y) +
                randomUniform(-params.grain, params.grain);
            Color c = {(unsigned char)(params.sand_color.r * brightness),
                       (unsigned char)(params.sand_color.g * brightness),
                       (unsigned char)(params.sand_color.b * brightness), 255};
            ImageDrawPixel(&sand, x, y, c);
        }
    Texture2D texture = LoadTextureFromImage(sand);
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    UnloadImage(bend);
    UnloadImage(mottle);
    UnloadImage(sand);
    return texture;
}

// Caustics are the edges of a drifting Voronoi pattern (where the two nearest
// cell points are equidistant).
constexpr const char *CAUSTICS_SHADER = R"(
#version 330
in vec4 fragColor;
uniform float time;
uniform vec2 worldSize;
uniform vec2 renderSize;
uniform float cellSize;
uniform float drift;
uniform float strength;
uniform vec3 lightColor;
out vec4 finalColor;

vec2 hash2(vec2 p) {
    p = vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)));
    return fract(sin(p) * 43758.5453);
}

float edgeDistance(vec2 p, float phase) {
    vec2 cell = floor(p);
    vec2 f = fract(p);
    float nearest = 8.0;
    float second = 8.0;
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x) {
            vec2 offset = vec2(x, y);
            vec2 h = hash2(cell + offset);
            vec2 point = offset + 0.5 + 0.4 * sin(phase + 6.2832 * h);
            float d = length(point - f);
            if (d < nearest) {
                second = nearest;
                nearest = d;
            } else if (d < second) {
                second = d;
            }
        }
    return second - nearest;
}

float lines(float edge) {
    float l = 1.0 - smoothstep(0.0, 0.18, edge);
    return l * l;
}

void main() {
    vec2 screen = vec2(gl_FragCoord.x, renderSize.y - gl_FragCoord.y) / renderSize;
    vec2 p = screen * worldSize / cellSize;
    float phase = time * drift;
    vec2 warp = 0.35 * vec2(sin(0.7 * p.y + phase), cos(0.6 * p.x - 0.8 * phase)) +
                0.18 * vec2(sin(2.3 * p.y - 1.4 * phase), cos(2.1 * p.x + 1.2 * phase)) +
                0.08 * vec2(sin(4.7 * p.y + 0.9 * phase), cos(5.1 * p.x - 1.7 * phase));
    float light = lines(edgeDistance(p + warp, phase));
    finalColor = vec4(fragColor.rgb + strength * light * lightColor, fragColor.a);
}
)";

Seabed loadSeabed(const SeabedParams &params, const ViewParams &view) {
    Seabed seabed;
    seabed.sand = makeSandTexture(GetRenderWidth(), GetRenderHeight(), params,
                                  view);
    seabed.caustics = LoadShaderFromMemory(nullptr, CAUSTICS_SHADER);
    seabed.time_loc = GetShaderLocation(seabed.caustics, "time");
    World world = worldSize(view);
    Vector2 world_size = {world.width, world.height};
    Vector2 render_size = {(float)GetRenderWidth(), (float)GetRenderHeight()};
    Vector3 light_color = {params.caustic_color.r / 255.0f,
                           params.caustic_color.g / 255.0f,
                           params.caustic_color.b / 255.0f};
    auto set = [&](const char *name, const void *value, int type) {
        SetShaderValue(seabed.caustics,
                       GetShaderLocation(seabed.caustics, name), value, type);
    };
    set("worldSize", &world_size, SHADER_UNIFORM_VEC2);
    set("renderSize", &render_size, SHADER_UNIFORM_VEC2);
    set("cellSize", &params.caustic_cell_size, SHADER_UNIFORM_FLOAT);
    set("drift", &params.caustic_drift, SHADER_UNIFORM_FLOAT);
    set("strength", &params.caustic_strength, SHADER_UNIFORM_FLOAT);
    set("lightColor", &light_color, SHADER_UNIFORM_VEC3);
    return seabed;
}

void unloadSeabed(const Seabed &seabed) {
    UnloadShader(seabed.caustics);
    UnloadTexture(seabed.sand);
}

static void drawFullScreen(const Texture2D &texture, const ViewParams &view) {
    DrawTexturePro(texture,
                   {0, 0, (float)texture.width, (float)texture.height},
                   {0, 0, (float)view.window_width, (float)view.window_height},
                   {0, 0}, 0.0f, WHITE);
}

void drawSeabed(const Seabed &seabed, const ViewParams &view) {
    drawFullScreen(seabed.sand, view);
}

void beginCausticLight(const Seabed &seabed, float time) {
    SetShaderValue(seabed.caustics, seabed.time_loc, &time,
                   SHADER_UNIFORM_FLOAT);
    BeginShaderMode(seabed.caustics);
}

BloodCloud spawnBloodCloud(Vector2 pos) {
    BloodCloud cloud{pos, 0.0f, {}};
    for (BloodPuff &puff : cloud.puffs) {
        float angle = randomUniform(0.0f, 2 * PI);
        puff = {{std::cos(angle), std::sin(angle)},
                randomUniform(0.0f, 1.0f),
                randomUniform(0.5f, 1.0f)};
    }
    return cloud;
}

void ageBloodClouds(std::vector<BloodCloud> &clouds, float dt,
                    const BloodParams &blood) {
    for (BloodCloud &c : clouds)
        c.age += dt;
    std::erase_if(clouds,
                  [&](const BloodCloud &c) { return c.age > blood.lifetime; });
}

static Vector2 toPixels(Vector2 p, float meters_per_pixel) {
    return p / meters_per_pixel;
}

constexpr Vector2 FISH_OUTLINE[] = {
    {0.5f, 0.0f},    {0.46f, 0.35f},  {0.4f, 0.62f},   {0.32f, 0.83f},
    {0.22f, 0.96f},  {0.12f, 1.0f},   {0.02f, 0.96f},  {-0.07f, 0.82f},
    {-0.15f, 0.6f},  {-0.21f, 0.4f},  {-0.27f, 0.27f}, {-0.33f, 0.24f},
    {-0.39f, 0.29f}, {-0.45f, 0.37f}, {-0.5f, 0.44f}};

constexpr int FISH_OUTLINE_SIZE = sizeof(FISH_OUTLINE) / sizeof(Vector2);

void drawFish(const Kinematics &kin, float tail_phase, Color color,
              const FishLookParams &look, const ViewParams &view) {
    Vector2 fwd = kin.heading;
    Vector2 left = {fwd.y, -fwd.x};
    Vector2 strip[2 * FISH_OUTLINE_SIZE];
    for (int i = 0; i < FISH_OUTLINE_SIZE; ++i) {
        float s = 0.5f - FISH_OUTLINE[i].x;
        float wave = look.wave_amplitude * look.length * s * s *
                     std::sin(look.wave_number * s - tail_phase);
        Vector2 centre =
            kin.pos + fwd * (FISH_OUTLINE[i].x * look.length) + left * wave;
        Vector2 side = left * (FISH_OUTLINE[i].y * look.width / 2);
        strip[2 * i] = toPixels(centre - side, view.meters_per_pixel);
        strip[2 * i + 1] = toPixels(centre + side, view.meters_per_pixel);
    }
    DrawTriangleStrip(strip, 2 * FISH_OUTLINE_SIZE, color);
}

static std::vector<Vector2> toPixels(const std::vector<Vector2> &points,
                                     float meters_per_pixel) {
    std::vector<Vector2> pixels;
    pixels.reserve(points.size());
    for (Vector2 p : points)
        pixels.push_back(toPixels(p, meters_per_pixel));
    return pixels;
}

static void drawSpineStrip(const SpineStrip &band, Color color,
                           float meters_per_pixel) {
    std::vector<Vector2> strip;
    strip.reserve(2 * band.left.size());
    for (size_t i = 0; i < band.left.size(); ++i) {
        strip.push_back(toPixels(band.right[i], meters_per_pixel));
        strip.push_back(toPixels(band.left[i], meters_per_pixel));
    }
    DrawTriangleStrip(strip.data(), (int)strip.size(), color);
}

static void vertex(Vector2 p, Color color, float meters_per_pixel) {
    rlColor4ub(color.r, color.g, color.b, color.a);
    Vector2 px = toPixels(p, meters_per_pixel);
    rlVertex2f(px.x, px.y);
}

// The body's cross-section is a half-cylinder: u is the signed offset from the
// centre line over the shade width, positive toward left.
static Color litColor(Vector2 left, float u, const SharkLookParams &look) {
    u = Clamp(u, -1.0f, 1.0f);
    Vector3 normal = {u * left.x, u * left.y,
                      std::sqrt(std::max(0.0f, 1.0f - u * u))};
    float diffuse = std::max(
        0.0f, Vector3DotProduct(normal, Vector3Normalize(look.light_direction)));
    return ColorLerp(look.shadow_color, look.color, diffuse);
}

static Color flatLitColor(const SharkLookParams &look) {
    return litColor({0.0f, 0.0f}, 0.0f, look);
}

struct ShadedVertex {
    Vector2 pos;
    Color color;
};

static void vertex(ShadedVertex v, float meters_per_pixel) {
    vertex(v.pos, v.color, meters_per_pixel);
}

// Same winding as drawSpineStrip, with columns ordered right to left.
static void drawLitSpineStrip(const SpineStrip &band,
                              const std::vector<float> &shade_widths,
                              const SharkLookParams &look,
                              float meters_per_pixel) {
    constexpr int COLUMNS = 2 * SHARK_SHADE_STEPS_PER_SIDE + 1;
    auto row = [&](size_t i) {
        Vector2 centre = (band.left[i] + band.right[i]) / 2;
        Vector2 to_left = band.left[i] - centre;
        float half_width = Vector2Length(to_left);
        Vector2 left = to_left / half_width;
        std::array<ShadedVertex, COLUMNS> vertices;
        for (int k = 0; k < COLUMNS; ++k) {
            float fraction = (float)(k - SHARK_SHADE_STEPS_PER_SIDE) /
                             SHARK_SHADE_STEPS_PER_SIDE;
            float u = fraction * half_width / shade_widths[i];
            vertices[k] = {centre + to_left * fraction, litColor(left, u, look)};
        }
        return vertices;
    };
    rlBegin(RL_TRIANGLES);
    auto front = row(0);
    for (size_t i = 0; i + 1 < band.left.size(); ++i) {
        auto back = row(i + 1);
        for (int k = 0; k + 1 < COLUMNS; ++k) {
            vertex(front[k], meters_per_pixel);
            vertex(front[k + 1], meters_per_pixel);
            vertex(back[k], meters_per_pixel);
            vertex(back[k], meters_per_pixel);
            vertex(front[k + 1], meters_per_pixel);
            vertex(back[k + 1], meters_per_pixel);
        }
        front = back;
    }
    rlEnd();
}

struct HeadExtent {
    float half_span; // [m]
    float rear;      // [m] behind the nose
};

static HeadExtent headExtent(const std::vector<Vector2> &head, Vector2 forward) {
    Vector2 left = {forward.y, -forward.x};
    HeadExtent extent{0.0f, 0.0f};
    for (Vector2 p : head) {
        extent.half_span = std::max(
            extent.half_span, std::abs(Vector2DotProduct(p - head[0], left)));
        extent.rear =
            std::max(extent.rear, -Vector2DotProduct(p - head[0], forward));
    }
    return extent;
}

// Just behind the head the body takes the head's shade width, so the two
// shade as one shape, then eases back to its own half-width.
static std::vector<float> bodyShadeWidths(const SpineStrip &band,
                                          HeadExtent head, float length,
                                          float head_shade_blend) {
    size_t n = band.left.size();
    std::vector<float> widths(n);
    for (size_t i = 0; i < n; ++i) {
        float arc = length * i / (n - 1);
        float t = Clamp((arc - head.rear) / head_shade_blend, 0.0f, 1.0f);
        float head_weight = 1.0f - t * t * (3.0f - 2.0f * t);
        float half_width = Vector2Distance(band.left[i], band.right[i]) / 2;
        widths[i] = std::max(half_width, head.half_span * head_weight);
    }
    return widths;
}

// Lit as a cross-section through axis, the centre line, like the body.
static void drawLitFan(const std::vector<Vector2> &fan, Vector2 axis,
                       Vector2 forward, float shade_width,
                       const SharkLookParams &look, float meters_per_pixel) {
    Vector2 left = {forward.y, -forward.x};
    auto shade = [&](size_t i) {
        float u = Vector2DotProduct(fan[i] - axis, left) / shade_width;
        return litColor(left, u, look);
    };
    rlBegin(RL_TRIANGLES);
    for (size_t i = 1; i + 1 < fan.size(); ++i) {
        vertex(fan[0], shade(0), meters_per_pixel);
        vertex(fan[i], shade(i), meters_per_pixel);
        vertex(fan[i + 1], shade(i + 1), meters_per_pixel);
    }
    rlEnd();
}

// Fin vertices 1 and the last lie on the body edge at the root's ends.
static void drawFinSeam(const std::vector<Vector2> &fin,
                        const SharkLookParams &look, float meters_per_pixel) {
    DrawLineEx(toPixels(fin[1], meters_per_pixel),
               toPixels(fin.back(), meters_per_pixel),
               look.seam_width / meters_per_pixel, look.marking_color);
}

void drawShark(const SharkBody &body, float length,
               const SharkLookParams &look, const ViewParams &view) {
    float mpp = view.meters_per_pixel;
    BodyShape shape = buildBodyShape(body.spine, length);
    for (int fin : {BodyShape::PECTORAL_LEFT, BodyShape::PECTORAL_RIGHT,
                    BodyShape::PELVIC_LEFT, BodyShape::PELVIC_RIGHT}) {
        std::vector<Vector2> fan = toPixels(shape.rigid_parts[fin], mpp);
        DrawTriangleFan(fan.data(), (int)fan.size(), flatLitColor(look));
    }
    const std::vector<Vector2> &head = shape.rigid_parts[BodyShape::CEPHALOFOIL];
    Vector2 forward = Vector2Normalize(body.spine[0] - body.spine[1]);
    HeadExtent head_extent = headExtent(head, forward);
    SpineStrip outline = {shape.left, shape.right};
    drawLitSpineStrip(
        outline,
        bodyShadeWidths(outline, head_extent, length, look.head_shade_blend),
        look, mpp);
    drawLitFan(head, head[0], forward, head_extent.half_span, look, mpp);
    for (const std::vector<Vector2> &eye : shape.eye_bumps)
        drawLitFan(eye, head[0], forward, head_extent.half_span, look, mpp);
    for (int fin : {BodyShape::PECTORAL_LEFT, BodyShape::PECTORAL_RIGHT,
                    BodyShape::PELVIC_LEFT, BodyShape::PELVIC_RIGHT})
        drawFinSeam(shape.rigid_parts[fin], look, mpp);
    for (const SpineStrip &fin : shape.dorsal_fins)
        drawSpineStrip(fin, look.marking_color, mpp);
}

void drawBloodCloud(const BloodCloud &cloud, const BloodParams &blood,
                    const ViewParams &view) {
    float life_left = 1.0f - cloud.age / blood.lifetime;
    float growth = 1.0f - std::exp(-cloud.age / blood.spread_time);
    Color color = Fade(blood.color, blood.puff_alpha * life_left * life_left);
    float radius =
        Lerp(blood.puff_radius_start, blood.puff_radius_end, growth);
    for (const BloodPuff &puff : cloud.puffs) {
        Vector2 centre = cloud.pos + puff.direction * (blood.spread *
                                                       puff.spread_scale *
                                                       growth);
        DrawCircleV(toPixels(centre, view.meters_per_pixel),
                    radius * puff.radius_scale / view.meters_per_pixel, color);
    }
}

void drawWarningOverlay(const std::vector<std::string> &lines,
                        const WarningOverlayParams &overlay) {
    if (lines.empty())
        return;
    int widest = 0;
    for (const std::string &line : lines)
        widest = std::max(widest, MeasureText(line.c_str(), overlay.font_size));
    int line_height = overlay.font_size + overlay.line_spacing;
    int height = (int)lines.size() * line_height - overlay.line_spacing;
    DrawRectangle(overlay.margin, overlay.margin, widest + 2 * overlay.padding,
                  height + 2 * overlay.padding, overlay.background);
    int y = overlay.margin + overlay.padding;
    for (const std::string &line : lines) {
        DrawText(line.c_str(), overlay.margin + overlay.padding, y,
                 overlay.font_size, overlay.text_color);
        y += line_height;
    }
}
