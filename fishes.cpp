#include "kinematics.h"
#include "motion.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "shark_avoidance.h"
#include "shark_body.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

constexpr int N_FISH = 4000;
constexpr int N_SHARKS = 2;

constexpr float FISH_WIDTH = 0.05f;
constexpr float FISH_LENGTH = 0.25f;

constexpr float FISH_HUE = 210.0f;       // [deg]
constexpr float FISH_HUE_JITTER = 10.0f; // [deg]
constexpr float FISH_SATURATION_MIN = 0.75f;
constexpr float FISH_SATURATION_MAX = 1.0f;
constexpr float FISH_VALUE_MIN = 0.7f;
constexpr float FISH_VALUE_MAX = 0.95f;

// Tail wave h(s) = A·L·s²·sin(k·s − phase), s from 0 at the nose to 1 at the
// tail tip. A and k as for the shark body wave. The tail-beat rate is the
// Strouhal number St = f·(2·A·L)/v, dimensionless.
constexpr float FISH_WAVE_AMPLITUDE = 0.1f;
constexpr float FISH_WAVE_NUMBER = 5.3f;
constexpr float FISH_TAIL_BEAT_RATE = 0.2f;

constexpr MotionParams FISH_MOTION = {.v_min = 0.4f,
                                      .v_cruise = 0.6f,
                                      .v_max = 1.5f,
                                      .r_max = 6.0f,
                                      .T_v = 0.12f,
                                      .T_r = 0.08f,
                                      .K_phi = 5.0f,
                                      .tau = 0.3f,
                                      .wall_clearance = 0.0f};

constexpr float FISH_SIGHT_RANGE = 0.7f;
constexpr float FISH_FLEE_RANGE = 3.5f;
constexpr float FISH_COMFORT_RANGE = 0.3f;

constexpr float SHARK_LENGTH = 3.0f;
constexpr Color SHARK_COLOR = {76, 77, 78, 255};
constexpr Color SHARK_SHADOW_COLOR = {48, 49, 50, 255};
constexpr Color SHARK_MARKING_COLOR = {40, 41, 42, 255};
constexpr float SHARK_SEAM_WIDTH = 0.02f; // [m]
constexpr float SHARK_HEAD_SHADE_BLEND = 0.15f * SHARK_LENGTH; // [m]
// Toward the light; x right and y down on screen, z toward the viewer.
constexpr Vector3 SHARK_LIGHT_DIRECTION = {0.5f, -0.3f, 0.8f};
constexpr int SHARK_SHADE_STEPS_PER_SIDE = 6;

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
constexpr float FISH_ESCAPE_RANGE = 1.2*SHARK_TURN_RADIUS_AT_V_MAX;
// Angle between the shark's heading and a close fish's escape direction.
constexpr float FISH_BREAK_ANGLE = 60.0f * DEG2RAD;

constexpr BodyParams SHARK_BODY = {.length = SHARK_LENGTH,
                                   .node_count = 24,
                                   .wave_amplitude = 0.1f,
                                   .wave_number = 5.3f,
                                   .strouhal = 0.3f,
                                   .length_passes = 1,
                                   .front_stiff_s = 0.35f,
                                   .glide_full_yaw_rate = 0.8f,
                                   .glide_time_constant = 1.0f};

constexpr float SHARK_SIGHT_RANGE = 8.0f;
constexpr float SHARK_COMFORT_RANGE = 6.0f;
constexpr float SHARK_HUNGER_RATE = 0.05f;
constexpr float SHARK_EAT_DISTANCE = 0.3f;
constexpr float SHARK_EAT_DURATION = 5.0f;

constexpr int BLOOD_PUFFS = 10;
constexpr Color BLOOD_COLOR = {190, 15, 25, 255};
constexpr float BLOOD_PUFF_ALPHA = 0.25f;
constexpr float BLOOD_LIFETIME = 4.0f;           // [s]
constexpr float BLOOD_SPREAD_TIME = 1.0f;        // [s]
constexpr float BLOOD_SPREAD = 0.35f;            // [m]
constexpr float BLOOD_PUFF_RADIUS_START = 0.06f; // [m]
constexpr float BLOOD_PUFF_RADIUS_END = 0.3f;    // [m]

constexpr Color SAND_COLOR = {12, 16, 22, 255};
constexpr float SAND_RIPPLE_WAVELENGTH = 0.45f; // [m]
// Direction the ripples advance in, from +x toward +y (screen down).
constexpr float SAND_RIPPLE_ANGLE = 45.0f * DEG2RAD;
constexpr float SAND_RIPPLE_BEND = 30.0f; // [rad per unit of noise]
// Fraction of a ripple wavelength on the gentle up-current slope.
constexpr float SAND_RIPPLE_STOSS = 0.75f;
// Drawn at 1/SAND_BEND_DOWNSAMPLE resolution so the crests bend without
// jitter.
constexpr int SAND_BEND_DOWNSAMPLE = 16;
// Brightness factors applied to SAND_COLOR.
constexpr float SAND_RIPPLE_CONTRAST = 0.1f;
constexpr float SAND_MOTTLE = 0.12f;
constexpr float SAND_GRAIN = 0.03f;
constexpr float SAND_BEND_SCALE = 2.0f;   // [Perlin periods per window width]
constexpr float SAND_MOTTLE_SCALE = 4.0f; // [Perlin periods per window width]

constexpr float CAUSTIC_CELL_SIZE = 2.0f;  // [m]
constexpr float CAUSTIC_DRIFT = 0.25f;     // [rad/s]
constexpr float CAUSTIC_STRENGTH = 0.045f; // [fraction of full white]
constexpr Color CAUSTIC_COLOR = {200, 225, 255, 255};

constexpr float SPAWN_MARGIN = 1.0f;
constexpr float MAX_DT = 1.0f / 30.0f;

constexpr float WALL_BUFFER_DIST = 3.0f;
constexpr float SHARK_WALL_BUFFER_DIST = 1.5f;
constexpr float SAFETY_MARGIN = 0.1f;
constexpr float W_WALLS = 5.0f; // [m/s^2]
constexpr float T_ALIGN = 0.3f;
constexpr float T_CRUISE = 0.5f;
constexpr float W_COHERENCE = 1.0f;        // [1/s^2]
constexpr float W_FISH_SEPARATION = 1.5f;  // [m/s^2]
constexpr float W_SHARK_SEPARATION = 4.0f; // [m/s^2]
constexpr float W_FLEE = 3.0f;             // [m/s^2]
constexpr float W_CHASE = 3.0f;            // [m/s^2]

struct Fish {
    Kinematics kin;
    bool dead;
    float tail_phase;
    Color color;
};

struct BloodPuff {
    Vector2 direction;
    float spread_scale;
    float radius_scale;
};

struct BloodCloud {
    Vector2 pos;
    float age;
    std::array<BloodPuff, BLOOD_PUFFS> puffs;
};

struct Target {
    int index;
    Vector2 relative_pos;
    float distance;
};

struct Hunger {
    float value;
    float time;
};

struct Shark {
    Kinematics kin;
    Target target{-1, {0, 0}, 0};
    Hunger hunger;
    SharkBody body;
};

constexpr float GRID_CELL_SIZE = 1.0f;
constexpr int GX = (int)(WORLD_WIDTH / GRID_CELL_SIZE) + 1;
constexpr int GY = (int)(WORLD_HEIGHT / GRID_CELL_SIZE) + 1;

struct Grid {
    std::vector<int> cell_start = std::vector<int>(GX * GY + 1);
    std::vector<int> fill = std::vector<int>(GX * GY);
    std::vector<int> fish_by_cell;

    static int cx(float x) {
        return std::clamp((int)(x / GRID_CELL_SIZE), 0, GX - 1);
    }
    static int cy(float y) {
        return std::clamp((int)(y / GRID_CELL_SIZE), 0, GY - 1);
    }

    void build(const std::vector<Fish> &fish) {
        std::fill(cell_start.begin(), cell_start.end(), 0);
        fish_by_cell.resize(fish.size());
        for (const Fish &f : fish)
            cell_start[cy(f.kin.pos.y) * GX + cx(f.kin.pos.x) + 1]++;
        for (int c = 0; c < GX * GY; ++c)
            cell_start[c + 1] += cell_start[c];
        std::copy(cell_start.begin(), cell_start.end() - 1, fill.begin());
        for (int i = 0; i < (int)fish.size(); ++i) {
            const Vector2 &p = fish[i].kin.pos;
            fish_by_cell[fill[cy(p.y) * GX + cx(p.x)]++] = i;
        }
    }

    template <class F>
    void forFishInCellsAround(Vector2 p, float radius, F &&f) const {
        int cell_reach = (int)std::ceil(radius / GRID_CELL_SIZE);
        int x0 = cx(p.x), y0 = cy(p.y);
        for (int y = std::max(y0 - cell_reach, 0);
             y <= std::min(y0 + cell_reach, GY - 1); ++y)
            for (int x = std::max(x0 - cell_reach, 0);
                 x <= std::min(x0 + cell_reach, GX - 1); ++x)
                for (int k = cell_start[y * GX + x];
                     k < cell_start[y * GX + x + 1]; ++k)
                    f(fish_by_cell[k]);
    }
};

Target sharkGetTarget(int i, const std::vector<Shark> &sharks,
                      const std::vector<Fish> &fish, const Grid &grid);

Vector2 desiredFishAcceleration(int i, const std::vector<Shark> &sharks,
                                const std::vector<Fish> &fish,
                                const MotionParams &params, const Grid &grid);

Vector2 desiredSharkAcceleration(int i, const std::vector<Shark> &sharks,
                                 const MotionParams &params);

Commands getCommands(const Vector2 &a_des_world, const Kinematics &kin,
                     const MotionParams &params);

std::vector<OtherShark> otherSharks(int i, const std::vector<Shark> &sharks);

Commands safetyFilter(Commands cmd, const Kinematics &kin,
                      const MotionParams &params);

Hunger sharkUpdateHunger(const Shark &shark, float dt);

std::vector<Vector2> killFish(std::vector<Shark> &sharks,
                              std::vector<Fish> &fish);

float advanceTailPhase(float phase, float v, float dt);

Color randomFishColor();

BloodCloud spawnBloodCloud(Vector2 pos);

void drawBody(const Kinematics &kin, float tail_phase, float length,
              float width, Color color);

void drawShark(const SharkBody &body, Color lit_color, Color shadow_color,
               Color marking_color);

void drawBloodCloud(const BloodCloud &cloud);

struct Seabed {
    Texture2D sand;
    Shader caustics;
    int time_loc;
};

Texture2D makeSandTexture(int width, int height);

Seabed loadSeabed();

void unloadSeabed(const Seabed &seabed);

void drawSeabed(const Seabed &seabed);

void beginCausticLight(const Seabed &seabed, float time);

float randomUniform(float lo, float hi) {
    constexpr int RESOLUTION = 1 << 20;
    return lo + (hi - lo) * (float)GetRandomValue(0, RESOLUTION) / RESOLUTION;
}

Kinematics randomStart(float v) {
    return {{randomUniform(SPAWN_MARGIN, WORLD_WIDTH - SPAWN_MARGIN),
             randomUniform(SPAWN_MARGIN, WORLD_HEIGHT - SPAWN_MARGIN)},
            GetRandomValue(0, 359) * DEG2RAD,
            v,
            0.0f};
}

int main() {
    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Fishes");
    SetTargetFPS(GetMonitorRefreshRate(GetCurrentMonitor()));
    Seabed seabed = loadSeabed();

    std::vector<Fish> fish_old(N_FISH), fish_new(N_FISH);
    std::vector<Shark> sharks_old(N_SHARKS), sharks_new(N_SHARKS);
    std::vector<BloodCloud> blood_clouds;

    for (Fish &f : fish_old) {
        f.kin = randomStart(FISH_MOTION.v_cruise);
        f.dead = false;
        f.tail_phase = randomUniform(0.0f, 2 * PI);
        f.color = randomFishColor();
    }

    for (Shark &s : sharks_old) {
        s.kin = randomStart(SHARK_MOTION.v_cruise);
        s.hunger.value = 0.0f;
        s.hunger.time = 0.0f;
        s.body = seedSharkBody(s.kin, SHARK_BODY);
    }

    Grid grid;

    while (!WindowShouldClose()) {
        float dt = std::min(GetFrameTime(), MAX_DT);
        grid.build(fish_old);

#pragma omp parallel for
        for (int i = 0; i < (int)fish_old.size(); ++i) {
            fish_new[i] = fish_old[i];
            if (fish_old[i].dead) {
                continue;
            }
            Vector2 a = desiredFishAcceleration(i, sharks_old, fish_old,
                                                FISH_MOTION, grid);
            Commands cmd = getCommands(a, fish_old[i].kin, FISH_MOTION);
            cmd = safetyFilter(cmd, fish_old[i].kin, FISH_MOTION);
            fish_new[i].kin = integrate(fish_old[i].kin, cmd, FISH_MOTION, dt);
            fish_new[i].tail_phase =
                advanceTailPhase(fish_old[i].tail_phase, fish_new[i].kin.v, dt);
        }

        for (int i = 0; i < (int)sharks_old.size(); ++i) {
            sharks_new[i] = sharks_old[i];
            Vector2 a = desiredSharkAcceleration(i, sharks_old, SHARK_MOTION);
            Commands cmd = getCommands(a, sharks_old[i].kin, SHARK_MOTION);
            cmd = avoidSharks(sharks_old[i].kin, cmd,
                              otherSharks(i, sharks_old), SHARK_MOTION);
            cmd = safetyFilter(cmd, sharks_old[i].kin, SHARK_MOTION);
            sharks_new[i].kin =
                integrate(sharks_old[i].kin, cmd, SHARK_MOTION, dt);
            sharks_new[i].body = updateSharkBody(
                sharks_old[i].body, sharks_new[i].kin, SHARK_BODY, dt);
            sharks_new[i].hunger = sharkUpdateHunger(sharks_old[i], dt);
            sharks_new[i].target =
                sharkGetTarget(i, sharks_old, fish_old, grid);
        }

        for (Vector2 p : killFish(sharks_new, fish_new))
            blood_clouds.push_back(spawnBloodCloud(p));
        for (BloodCloud &c : blood_clouds)
            c.age += dt;
        std::erase_if(blood_clouds, [](const BloodCloud &c) {
            return c.age > BLOOD_LIFETIME;
        });

        BeginDrawing();
        ClearBackground(BLACK);
        drawSeabed(seabed);
        for (const Fish &f : fish_new)
            if (!f.dead) {
                drawBody(f.kin, f.tail_phase, FISH_LENGTH, FISH_WIDTH, f.color);
            }
        for (const BloodCloud &c : blood_clouds)
            drawBloodCloud(c);
        beginCausticLight(seabed, (float)GetTime());
        for (const Shark &s : sharks_new)
            drawShark(s.body, SHARK_COLOR, SHARK_SHADOW_COLOR,
                      SHARK_MARKING_COLOR);
        EndShaderMode();
        EndDrawing();

        std::swap(fish_old, fish_new);
        std::swap(sharks_old, sharks_new);
    }
    unloadSeabed(seabed);
    CloseWindow();
    return 0;
}
Hunger sharkUpdateHunger(const Shark &shark, float dt) {
    Hunger hunger;
    hunger.time = shark.hunger.time + dt;
    hunger.value = shark.hunger.value;
    if (hunger.time > SHARK_EAT_DURATION) {
        hunger.value = Clamp(hunger.value + SHARK_HUNGER_RATE * dt, 0, 1);
    }
    return hunger;
}
std::vector<Vector2> killFish(std::vector<Shark> &sharks,
                              std::vector<Fish> &fish) {
    std::vector<Vector2> killed;
    for (Shark &s : sharks) {
        if (s.target.index < 0) {
            continue;
        }
        Fish &target = fish[s.target.index];
        if ((s.target.distance < SHARK_EAT_DISTANCE) &&
            (std::abs(Vector2Angle(s.kin.heading, target.kin.heading)) <
             45 * DEG2RAD) &&
            (s.hunger.time > SHARK_EAT_DURATION)) {
            target.dead = true;
            killed.push_back(target.kin.pos);
            s.hunger.value = 0.0;
            s.hunger.time = 0.0;
        }
    }
    return killed;
}

float advanceTailPhase(float phase, float v, float dt) {
    float omega =
        2 * PI * FISH_TAIL_BEAT_RATE * v / (2 * FISH_WAVE_AMPLITUDE * FISH_LENGTH);
    return std::fmod(phase + omega * dt, 2 * PI);
}

Color randomFishColor() {
    return ColorFromHSV(FISH_HUE +
                            randomUniform(-FISH_HUE_JITTER, FISH_HUE_JITTER),
                        randomUniform(FISH_SATURATION_MIN, FISH_SATURATION_MAX),
                        randomUniform(FISH_VALUE_MIN, FISH_VALUE_MAX));
}

float noiseAt(const Image &noise, int x, int y) {
    return ((Color *)noise.data)[y * noise.width + x].r / 255.0f - 0.5f;
}

float rippleShade(float phase) {
    float f = phase / (2 * PI) - std::floor(phase / (2 * PI));
    if (f < SAND_RIPPLE_STOSS)
        return f / SAND_RIPPLE_STOSS - 0.5f;
    float lee = (f - SAND_RIPPLE_STOSS) / (1 - SAND_RIPPLE_STOSS);
    return 0.5f * std::cos(PI * lee);
}

Texture2D makeSandTexture(int width, int height) {
    Image bend = GenImagePerlinNoise(width / SAND_BEND_DOWNSAMPLE,
                                     height / SAND_BEND_DOWNSAMPLE, 0, 0,
                                     SAND_BEND_SCALE);
    ImageResize(&bend, width, height);
    Image mottle =
        GenImagePerlinNoise(width, height, width, height, SAND_MOTTLE_SCALE);
    Image sand = GenImageColor(width, height, SAND_COLOR);
    float pixels_per_meter = width / WORLD_WIDTH;
    float wave_number = 2 * PI / (SAND_RIPPLE_WAVELENGTH * pixels_per_meter);
    Vector2 advance = {std::cos(SAND_RIPPLE_ANGLE), std::sin(SAND_RIPPLE_ANGLE)};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            float phase = wave_number * (advance.x * x + advance.y * y) +
                          SAND_RIPPLE_BEND * noiseAt(bend, x, y);
            float brightness = 1.0f +
                               SAND_RIPPLE_CONTRAST * rippleShade(phase) +
                               SAND_MOTTLE * 2 * noiseAt(mottle, x, y) +
                               randomUniform(-SAND_GRAIN, SAND_GRAIN);
            Color c = {(unsigned char)(SAND_COLOR.r * brightness),
                       (unsigned char)(SAND_COLOR.g * brightness),
                       (unsigned char)(SAND_COLOR.b * brightness), 255};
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

Seabed loadSeabed() {
    Seabed seabed;
    seabed.sand = makeSandTexture(GetRenderWidth(), GetRenderHeight());
    seabed.caustics = LoadShaderFromMemory(nullptr, CAUSTICS_SHADER);
    seabed.time_loc = GetShaderLocation(seabed.caustics, "time");
    Vector2 world_size = {WORLD_WIDTH, WORLD_HEIGHT};
    Vector2 render_size = {(float)GetRenderWidth(), (float)GetRenderHeight()};
    Vector3 light_color = {CAUSTIC_COLOR.r / 255.0f, CAUSTIC_COLOR.g / 255.0f,
                           CAUSTIC_COLOR.b / 255.0f};
    auto set = [&](const char *name, const void *value, int type) {
        SetShaderValue(seabed.caustics,
                       GetShaderLocation(seabed.caustics, name), value, type);
    };
    set("worldSize", &world_size, SHADER_UNIFORM_VEC2);
    set("renderSize", &render_size, SHADER_UNIFORM_VEC2);
    set("cellSize", &CAUSTIC_CELL_SIZE, SHADER_UNIFORM_FLOAT);
    set("drift", &CAUSTIC_DRIFT, SHADER_UNIFORM_FLOAT);
    set("strength", &CAUSTIC_STRENGTH, SHADER_UNIFORM_FLOAT);
    set("lightColor", &light_color, SHADER_UNIFORM_VEC3);
    return seabed;
}

void unloadSeabed(const Seabed &seabed) {
    UnloadShader(seabed.caustics);
    UnloadTexture(seabed.sand);
}

void drawFullScreen(const Texture2D &texture) {
    DrawTexturePro(texture,
                   {0, 0, (float)texture.width, (float)texture.height},
                   {0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT}, {0, 0},
                   0.0f, WHITE);
}

void drawSeabed(const Seabed &seabed) { drawFullScreen(seabed.sand); }

// Shapes drawn until EndShaderMode() get the caustic light added to their
// colour; the shader ignores textures, so use it for untextured shapes only.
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

Vector2 toPixels(Vector2 p) { return p / METERS_PER_PIXEL; }

constexpr Vector2 FISH_OUTLINE[] = {
    {0.5f, 0.0f},    {0.46f, 0.35f},  {0.4f, 0.62f},   {0.32f, 0.83f},
    {0.22f, 0.96f},  {0.12f, 1.0f},   {0.02f, 0.96f},  {-0.07f, 0.82f},
    {-0.15f, 0.6f},  {-0.21f, 0.4f},  {-0.27f, 0.27f}, {-0.33f, 0.24f},
    {-0.39f, 0.29f}, {-0.45f, 0.37f}, {-0.5f, 0.44f}};

constexpr int FISH_OUTLINE_SIZE = sizeof(FISH_OUTLINE) / sizeof(Vector2);

void drawBody(const Kinematics &kin, float tail_phase, float length,
              float width, Color color) {
    Vector2 fwd = kin.heading;
    Vector2 left = {fwd.y, -fwd.x};
    Vector2 strip[2 * FISH_OUTLINE_SIZE];
    for (int i = 0; i < FISH_OUTLINE_SIZE; ++i) {
        float s = 0.5f - FISH_OUTLINE[i].x;
        float wave = FISH_WAVE_AMPLITUDE * length * s * s *
                     std::sin(FISH_WAVE_NUMBER * s - tail_phase);
        Vector2 centre =
            kin.pos + fwd * (FISH_OUTLINE[i].x * length) + left * wave;
        Vector2 side = left * (FISH_OUTLINE[i].y * width / 2);
        strip[2 * i] = toPixels(centre - side);
        strip[2 * i + 1] = toPixels(centre + side);
    }
    DrawTriangleStrip(strip, 2 * FISH_OUTLINE_SIZE, color);
}

std::vector<Vector2> toPixels(const std::vector<Vector2> &points) {
    std::vector<Vector2> pixels;
    pixels.reserve(points.size());
    for (Vector2 p : points)
        pixels.push_back(toPixels(p));
    return pixels;
}

void drawSpineStrip(const SpineStrip &band, Color color) {
    std::vector<Vector2> strip;
    strip.reserve(2 * band.left.size());
    for (size_t i = 0; i < band.left.size(); ++i) {
        strip.push_back(toPixels(band.right[i]));
        strip.push_back(toPixels(band.left[i]));
    }
    DrawTriangleStrip(strip.data(), (int)strip.size(), color);
}

void vertex(Vector2 p, Color color) {
    rlColor4ub(color.r, color.g, color.b, color.a);
    Vector2 px = toPixels(p);
    rlVertex2f(px.x, px.y);
}

// The body's cross-section is a half-cylinder: u is the signed offset from the
// centre line over the shade width, positive toward left.
Color litColor(Vector2 left, float u, Color lit_color, Color shadow_color) {
    u = Clamp(u, -1.0f, 1.0f);
    Vector3 normal = {u * left.x, u * left.y,
                      std::sqrt(std::max(0.0f, 1.0f - u * u))};
    float diffuse = std::max(
        0.0f,
        Vector3DotProduct(normal, Vector3Normalize(SHARK_LIGHT_DIRECTION)));
    return ColorLerp(shadow_color, lit_color, diffuse);
}

Color flatLitColor(Color lit_color, Color shadow_color) {
    return litColor({0.0f, 0.0f}, 0.0f, lit_color, shadow_color);
}

struct ShadedVertex {
    Vector2 pos;
    Color color;
};

void vertex(ShadedVertex v) { vertex(v.pos, v.color); }

// Same winding as drawSpineStrip, with columns ordered right to left.
void drawLitSpineStrip(const SpineStrip &band,
                       const std::vector<float> &shade_widths,
                       Color lit_color, Color shadow_color) {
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
            vertices[k] = {centre + to_left * fraction,
                           litColor(left, u, lit_color, shadow_color)};
        }
        return vertices;
    };
    rlBegin(RL_TRIANGLES);
    auto front = row(0);
    for (size_t i = 0; i + 1 < band.left.size(); ++i) {
        auto back = row(i + 1);
        for (int k = 0; k + 1 < COLUMNS; ++k) {
            vertex(front[k]);
            vertex(front[k + 1]);
            vertex(back[k]);
            vertex(back[k]);
            vertex(front[k + 1]);
            vertex(back[k + 1]);
        }
        front = back;
    }
    rlEnd();
}

struct HeadExtent {
    float half_span; // [m]
    float rear;      // [m] behind the nose
};

HeadExtent headExtent(const std::vector<Vector2> &head, Vector2 forward) {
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
std::vector<float> bodyShadeWidths(const SpineStrip &band, HeadExtent head,
                                   float length) {
    size_t n = band.left.size();
    std::vector<float> widths(n);
    for (size_t i = 0; i < n; ++i) {
        float arc = length * i / (n - 1);
        float t = Clamp((arc - head.rear) / SHARK_HEAD_SHADE_BLEND, 0.0f, 1.0f);
        float head_weight = 1.0f - t * t * (3.0f - 2.0f * t);
        float half_width = Vector2Distance(band.left[i], band.right[i]) / 2;
        widths[i] = std::max(half_width, head.half_span * head_weight);
    }
    return widths;
}

// Lit as a cross-section through axis, the centre line, like the body.
void drawLitFan(const std::vector<Vector2> &fan, Vector2 axis, Vector2 forward,
                float shade_width, Color lit_color, Color shadow_color) {
    Vector2 left = {forward.y, -forward.x};
    auto shade = [&](size_t i) {
        float u = Vector2DotProduct(fan[i] - axis, left) / shade_width;
        return litColor(left, u, lit_color, shadow_color);
    };
    rlBegin(RL_TRIANGLES);
    for (size_t i = 1; i + 1 < fan.size(); ++i) {
        vertex(fan[0], shade(0));
        vertex(fan[i], shade(i));
        vertex(fan[i + 1], shade(i + 1));
    }
    rlEnd();
}

// Fin vertices 1 and the last lie on the body edge at the root's ends.
void drawFinSeam(const std::vector<Vector2> &fin, Color color) {
    DrawLineEx(toPixels(fin[1]), toPixels(fin.back()),
               SHARK_SEAM_WIDTH / METERS_PER_PIXEL, color);
}

void drawShark(const SharkBody &body, Color lit_color, Color shadow_color,
               Color marking_color) {
    BodyShape shape = buildBodyShape(body.spine, SHARK_BODY.length);
    for (int fin : {BodyShape::PECTORAL_LEFT, BodyShape::PECTORAL_RIGHT,
                    BodyShape::PELVIC_LEFT, BodyShape::PELVIC_RIGHT}) {
        std::vector<Vector2> fan = toPixels(shape.rigid_parts[fin]);
        DrawTriangleFan(fan.data(), (int)fan.size(),
                        flatLitColor(lit_color, shadow_color));
    }
    const std::vector<Vector2> &head = shape.rigid_parts[BodyShape::CEPHALOFOIL];
    Vector2 forward = Vector2Normalize(body.spine[0] - body.spine[1]);
    HeadExtent head_extent = headExtent(head, forward);
    SpineStrip outline = {shape.left, shape.right};
    drawLitSpineStrip(
        outline, bodyShadeWidths(outline, head_extent, SHARK_BODY.length),
        lit_color, shadow_color);
    drawLitFan(head, head[0], forward, head_extent.half_span, lit_color,
               shadow_color);
    for (const std::vector<Vector2> &eye : shape.eye_bumps)
        drawLitFan(eye, head[0], forward, head_extent.half_span, lit_color,
                   shadow_color);
    for (int fin : {BodyShape::PECTORAL_LEFT, BodyShape::PECTORAL_RIGHT,
                    BodyShape::PELVIC_LEFT, BodyShape::PELVIC_RIGHT})
        drawFinSeam(shape.rigid_parts[fin], marking_color);
    for (const SpineStrip &fin : shape.dorsal_fins)
        drawSpineStrip(fin, marking_color);
}

void drawBloodCloud(const BloodCloud &cloud) {
    float life_left = 1.0f - cloud.age / BLOOD_LIFETIME;
    float growth = 1.0f - std::exp(-cloud.age / BLOOD_SPREAD_TIME);
    Color color = Fade(BLOOD_COLOR, BLOOD_PUFF_ALPHA * life_left * life_left);
    float radius = Lerp(BLOOD_PUFF_RADIUS_START, BLOOD_PUFF_RADIUS_END, growth);
    for (const BloodPuff &puff : cloud.puffs) {
        Vector2 centre =
            cloud.pos +
            puff.direction * (BLOOD_SPREAD * puff.spread_scale * growth);
        DrawCircleV(toPixels(centre),
                    radius * puff.radius_scale / METERS_PER_PIXEL, color);
    }
}

inline float wallRamp(float d, float buffer = WALL_BUFFER_DIST) {
    return Clamp(1.0f - d / buffer, 0.0f, 1.0f);
}

Vector2 wallRepulsion(Vector2 pos, float clearance,
                      float buffer = WALL_BUFFER_DIST) {
    return {wallRamp(pos.x - clearance, buffer) -
                wallRamp(WORLD_WIDTH - pos.x - clearance, buffer),
            wallRamp(pos.y - clearance, buffer) -
                wallRamp(WORLD_HEIGHT - pos.y - clearance, buffer)};
}

Vector2 fadeTowardWalls(Vector2 a, Vector2 pos, float clearance) {
    float toward_x_wall = (a.x < 0) ? wallRamp(pos.x - clearance)
                                    : wallRamp(WORLD_WIDTH - pos.x - clearance);
    float toward_y_wall = (a.y < 0)
                              ? wallRamp(pos.y - clearance)
                              : wallRamp(WORLD_HEIGHT - pos.y - clearance);
    return {a.x * (1.0f - toward_x_wall), a.y * (1.0f - toward_y_wall)};
}

Vector2 escapeDirection(Vector2 away, float distance, Vector2 fish_pos,
                        const Kinematics &shark) {
    float ahead_of_shark =
        std::max(Vector2DotProduct(away, shark.heading), 0.0f);
    float closeness = Clamp(1.0f - distance / FISH_ESCAPE_RANGE, 0.0f, 1.0f);
    Vector2 shark_left = {shark.heading.y, -shark.heading.x};
    float side = Vector2DotProduct(fish_pos - shark.pos, shark_left) >= 0.0f
                     ? 1.0f
                     : -1.0f;
    Vector2 break_direction = shark.heading * std::cos(FISH_BREAK_ANGLE) +
                              shark_left * (side * std::sin(FISH_BREAK_ANGLE));
    return Vector2Normalize(
        Vector2Lerp(away, break_direction, ahead_of_shark * closeness));
}

Target sharkGetTarget(int i, const std::vector<Shark> &sharks,
                      const std::vector<Fish> &fish, const Grid &grid) {
    const Kinematics &self = sharks[i].kin;
    int closest = -1;
    float closest_distance = SHARK_SIGHT_RANGE;
    Vector2 closest_relative_pos = {0.0f, 0.0f};
    grid.forFishInCellsAround(self.pos, SHARK_SIGHT_RANGE, [&](int f) {
        if (fish[f].dead) {
            return;
        }
        const Kinematics &candidate = fish[f].kin;
        Vector2 candidate_relative_pos = candidate.pos - self.pos;
        float distance = Vector2Length(candidate_relative_pos);
        if (distance < closest_distance && distance < SHARK_SIGHT_RANGE) {
            closest = f;
            closest_distance = distance;
            closest_relative_pos = candidate_relative_pos;
        }
    });
    return {closest, closest_relative_pos, closest_distance};
}

std::vector<OtherShark> otherSharks(int i, const std::vector<Shark> &sharks) {
    std::vector<OtherShark> others;
    others.reserve(sharks.size() - 1);
    for (int j = 0; j < (int)sharks.size(); ++j)
        if (j != i)
            others.push_back({sharks[j].kin, sharks[j].body.body_line});
    return others;
}

Vector2 desiredSharkAcceleration(int i, const std::vector<Shark> &sharks,
                                 const MotionParams &params) {

    const Shark &self = sharks[i];
    Vector2 a_sep{}, a_chase{};

    for (int j = 0; j < (int)sharks.size(); j++) {
        if (j == i) {
            continue;
        }
        Vector2 relative_pos =
            nearestPointOnBodyLine(self.kin.pos, sharks[j].body.body_line) -
            self.kin.pos;
        float distance = Vector2Length(relative_pos);
        if (distance < (SHARK_COMFORT_RANGE) && distance > 1e-6f) {

            a_sep -= relative_pos * (1.0f - distance / SHARK_COMFORT_RANGE) /
                     distance;
        }
    }

    Vector2 a_walls = wallRepulsion(self.kin.pos, params.wall_clearance,
                                    SHARK_WALL_BUFFER_DIST);

    Vector2 a_cruise = self.kin.heading * (params.v_cruise - self.kin.v);

    if (self.target.index >= 0 && self.target.distance > 1e-6f) {
        a_chase = self.target.relative_pos *
                  (1.0f - self.target.distance / SHARK_SIGHT_RANGE) /
                  self.target.distance;
    }
    Vector2 a_des = W_WALLS * a_walls + a_cruise / T_CRUISE +
                    W_SHARK_SEPARATION * a_sep +
                    W_CHASE * self.hunger.value * a_chase;
    return a_des;
}

Vector2 desiredFishAcceleration(int i, const std::vector<Shark> &sharks,
                                const std::vector<Fish> &fish,
                                const MotionParams &params, const Grid &grid) {

    const Kinematics &self = fish[i].kin;

    Vector2 a_sep{}, a_coh{}, a_align{}, a_flee{}, sum_pos{}, sum_vel{};

    int adj_fish = 0;
    grid.forFishInCellsAround(self.pos, FISH_SIGHT_RANGE, [&](int j) {
        if ((j == i) || fish[j].dead) {
            return;
        }
        const Kinematics &other = fish[j].kin;
        Vector2 relative_pos = other.pos - self.pos;
        float distance = Vector2Length(relative_pos);
        if (distance > (FISH_SIGHT_RANGE)) {
            return;
        }
        if (distance < (FISH_COMFORT_RANGE) && distance > 1e-6f) {

            a_sep -= relative_pos * (1.0f - distance / FISH_COMFORT_RANGE) /
                     distance;
        }
        adj_fish++;
        sum_pos += relative_pos;
        sum_vel += other.heading * other.v;
    });

    if (adj_fish > 0) {
        a_coh = sum_pos / adj_fish;
        a_align = (sum_vel / adj_fish) - self.heading * self.v;
    }

    Vector2 a_walls = wallRepulsion(self.pos, params.wall_clearance);

    Vector2 a_cruise = self.heading * (params.v_cruise - self.v);

    for (const Shark &s : sharks) {
        Vector2 relative_pos =
            nearestPointOnBodyLine(self.pos, s.body.body_line) - self.pos;
        float distance = Vector2Length(relative_pos);
        if (distance > (FISH_FLEE_RANGE) || distance < 1e-6f) {
            continue;
        }
        Vector2 away = relative_pos / -distance;
        a_flee += escapeDirection(away, distance, self.pos, s.kin) *
                  (1.0f - distance / FISH_FLEE_RANGE);
    }

    Vector2 a_des =
        W_WALLS * a_walls + a_align / T_ALIGN + a_cruise / T_CRUISE +
        W_COHERENCE * a_coh + W_FISH_SEPARATION * a_sep +
        W_FLEE * Vector2Normalize(
                     fadeTowardWalls(a_flee, self.pos, params.wall_clearance));
    return a_des;
}
Commands getCommands(const Vector2 &a_des_world, const Kinematics &kin,
                     const MotionParams &params) {
    Vector2 v_des = kin.v * kin.heading + a_des_world * params.tau;

    float phi_des = std::atan2(-v_des.y, v_des.x);
    float e_phi = Wrap(phi_des - kin.phi, -PI, PI);

    float r_cmd = Clamp(params.K_phi * e_phi, -params.r_max, params.r_max);
    float v_cmd =
        Clamp(std::hypot(v_des.x, v_des.y), params.v_min, params.v_max);
    return {v_cmd, r_cmd};
};

float circleClearance(Vector2 c, float R, float wall_clearance) {
    return std::min({c.x - R, WORLD_WIDTH - c.x - R, c.y - R,
                     WORLD_HEIGHT - c.y - R}) -
           wall_clearance;
}

Vector2 nearWallNormal(Vector2 p, float clearance) {
    float buffer = WALL_BUFFER_DIST + clearance;
    Vector2 n{0, 0};
    if (p.x < buffer)
        n.x += 1;
    if (p.x > WORLD_WIDTH - buffer)
        n.x -= 1;
    if (p.y < buffer)
        n.y += 1;
    if (p.y > WORLD_HEIGHT - buffer)
        n.y -= 1;
    return n;
}

Commands safetyFilter(Commands cmd, const Kinematics &kin,
                      const MotionParams &params) {
    Vector2 fwd = kin.heading;
    Vector2 left = {fwd.y, -fwd.x};
    float R = kin.v / params.r_max;
    float margin = kin.v * params.T_r + SAFETY_MARGIN;

    float clearPos =
        circleClearance(kin.pos + left * R, R, params.wall_clearance);
    float clearNeg =
        circleClearance(kin.pos - left * R, R, params.wall_clearance);

    Vector2 n = nearWallNormal(kin.pos, params.wall_clearance);
    bool heading_out = Vector2DotProduct(fwd, n) > 0.0f;
    if (heading_out || std::max(clearPos, clearNeg) >= margin)
        return cmd;
    float turn;
    if (std::abs(clearPos - clearNeg) < CLEARANCE_TIE)
        turn = (kin.r >= 0.0f) ? 1.0f : -1.0f;
    else
        turn = (clearPos > clearNeg) ? 1.0f : -1.0f;

    return {std::min(cmd.v_cmd, params.v_cruise), turn * params.r_max};
}
