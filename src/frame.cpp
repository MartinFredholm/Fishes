#include "frame.h"

#include "motion.h"
#include "raylib.h"
#include "shark_avoidance.h"
#include "shark_body.h"
#include <utility>

static Kinematics randomStart(float v, World world, float spawn_margin) {
    return {{randomUniform(spawn_margin, world.width - spawn_margin),
             randomUniform(spawn_margin, world.height - spawn_margin)},
            GetRandomValue(0, 359) * DEG2RAD,
            v,
            0.0f};
}

SimulationState spawnSimulation(World world, int fish_count, int shark_count,
                                const ParameterSet &params, float spawn_margin,
                                float grid_cell_size) {
    SimulationState state{.fish = std::vector<Fish>(fish_count),
                          .sharks = std::vector<Shark>(shark_count),
                          .blood_clouds = {},
                          .grid = Grid(world, grid_cell_size),
                          .next_fish = std::vector<Fish>(fish_count),
                          .next_sharks = std::vector<Shark>(shark_count)};

    for (Fish &f : state.fish) {
        f.kin = randomStart(params.fish_motion.v_cruise, world, spawn_margin);
        f.dead = false;
        f.tail_phase = randomUniform(0.0f, 2 * PI);
        f.color = randomFishColor(params.fish_look);
    }

    for (Shark &s : state.sharks) {
        s.kin = randomStart(params.shark_motion.v_cruise, world, spawn_margin);
        s.hunger.value = 0.0f;
        s.hunger.time = 0.0f;
        s.body = seedSharkBody(s.kin, params.shark_body);
    }
    return state;
}

void resizeWorld(SimulationState &state, World world,
                 const ParameterSet &params, float grid_cell_size) {
    keepInside(world, state.fish, state.sharks, params.fish_motion,
               params.shark_motion);
    state.grid = Grid(world, grid_cell_size);
}

static void simulate(SimulationState &state, const ParameterSet &params,
                     World world, float dt) {
    const std::vector<Fish> &fish_old = state.fish;
    const std::vector<Shark> &sharks_old = state.sharks;
    std::vector<Fish> &fish_new = state.next_fish;
    std::vector<Shark> &sharks_new = state.next_sharks;
    Grid &grid = state.grid;

    grid.build(fish_old);

#pragma omp parallel for
    for (int i = 0; i < (int)fish_old.size(); ++i) {
        fish_new[i] = fish_old[i];
        if (fish_old[i].dead) {
            continue;
        }
        Vector2 a = desiredFishAcceleration(i, sharks_old, fish_old,
                                            params.fish_motion, grid,
                                            params.fish_steering, world);
        Commands cmd = getCommands(a, fish_old[i].kin, params.fish_motion);
        cmd = safetyFilter(cmd, fish_old[i].kin, params.fish_motion,
                           params.safety, world);
        fish_new[i].kin =
            integrate(fish_old[i].kin, cmd, params.fish_motion, dt);
        fish_new[i].tail_phase = advanceTailPhase(
            fish_old[i].tail_phase, fish_new[i].kin.v, dt, params.fish_look);
    }

    for (int i = 0; i < (int)sharks_old.size(); ++i) {
        sharks_new[i] = sharks_old[i];
        Vector2 a = desiredSharkAcceleration(i, sharks_old, params.shark_motion,
                                             params.shark_steering, world);
        Commands cmd = getCommands(a, sharks_old[i].kin, params.shark_motion);
        cmd = avoidSharks(sharks_old[i].kin, cmd, otherSharks(i, sharks_old),
                          params.shark_motion, world);
        cmd = safetyFilter(cmd, sharks_old[i].kin, params.shark_motion,
                           params.safety, world);
        sharks_new[i].kin =
            integrate(sharks_old[i].kin, cmd, params.shark_motion, dt);
        sharks_new[i].body = updateSharkBody(
            sharks_old[i].body, sharks_new[i].kin, params.shark_body, dt);
        sharks_new[i].hunger =
            sharkUpdateHunger(sharks_old[i], params.shark_hunting, dt);
        sharks_new[i].target = sharkGetTarget(i, sharks_old, fish_old, grid,
                                              params.shark_hunting);
    }

    for (Vector2 p : killFish(sharks_new, fish_new, params.shark_hunting))
        state.blood_clouds.push_back(spawnBloodCloud(p));
    ageBloodClouds(state.blood_clouds, dt, params.blood);

    std::swap(state.fish, state.next_fish);
    std::swap(state.sharks, state.next_sharks);
}

static void draw(const SimulationState &state, const ParameterSet &params,
                 const ViewParams &view, const Seabed &seabed,
                 const std::vector<std::string> &overlay_lines) {
    BeginDrawing();
    ClearBackground(BLACK);
    drawSeabed(seabed, view);
    for (const Fish &f : state.fish)
        if (!f.dead) {
            drawFish(f.kin, f.tail_phase, f.color, params.fish_look, view);
        }
    for (const BloodCloud &c : state.blood_clouds)
        drawBloodCloud(c, params.blood, view);
    beginCausticLight(seabed, (float)GetTime());
    for (const Shark &s : state.sharks)
        drawShark(s.body, params.shark_body.length, params.shark_look, view);
    EndShaderMode();
    drawWarningOverlay(overlay_lines, params.warning_overlay);
    EndDrawing();
}

void stepFrame(SimulationState &state, const ParameterSet &params,
               World world, const ViewParams &view, const Seabed &seabed,
               const std::vector<std::string> &overlay_lines, float dt) {
    simulate(state, params, world, dt);
    draw(state, params, view, seabed, overlay_lines);
}
