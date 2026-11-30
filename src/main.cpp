#include "config.h"
#include "drawing.h"
#include "kinematics.h"
#include "motion.h"
#include "raylib.h"
#include "shark_avoidance.h"
#include "shark_body.h"
#include "simulation.h"
#include <algorithm>
#include <vector>

Kinematics randomStart(float v) {
    return {{randomUniform(SPAWN_MARGIN, WORLD.width - SPAWN_MARGIN),
             randomUniform(SPAWN_MARGIN, WORLD.height - SPAWN_MARGIN)},
            GetRandomValue(0, 359) * DEG2RAD,
            v,
            0.0f};
}

int main() {
    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT);
    InitWindow(VIEW.window_width, VIEW.window_height, "Fishes");
    SetTargetFPS(GetMonitorRefreshRate(GetCurrentMonitor()));
    Seabed seabed = loadSeabed(SEABED, VIEW);

    std::vector<Fish> fish_old(N_FISH), fish_new(N_FISH);
    std::vector<Shark> sharks_old(N_SHARKS), sharks_new(N_SHARKS);
    std::vector<BloodCloud> blood_clouds;

    for (Fish &f : fish_old) {
        f.kin = randomStart(FISH_MOTION.v_cruise);
        f.dead = false;
        f.tail_phase = randomUniform(0.0f, 2 * PI);
        f.color = randomFishColor(FISH_LOOK);
    }

    for (Shark &s : sharks_old) {
        s.kin = randomStart(SHARK_MOTION.v_cruise);
        s.hunger.value = 0.0f;
        s.hunger.time = 0.0f;
        s.body = seedSharkBody(s.kin, SHARK_BODY);
    }

    Grid grid(WORLD, GRID_CELL_SIZE);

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
                                                FISH_MOTION, grid,
                                                FISH_STEERING, WORLD);
            Commands cmd = getCommands(a, fish_old[i].kin, FISH_MOTION);
            cmd = safetyFilter(cmd, fish_old[i].kin, FISH_MOTION, SAFETY,
                               WORLD);
            fish_new[i].kin = integrate(fish_old[i].kin, cmd, FISH_MOTION, dt);
            fish_new[i].tail_phase =
                advanceTailPhase(fish_old[i].tail_phase, fish_new[i].kin.v, dt,
                                 FISH_LOOK);
        }

        for (int i = 0; i < (int)sharks_old.size(); ++i) {
            sharks_new[i] = sharks_old[i];
            Vector2 a = desiredSharkAcceleration(i, sharks_old, SHARK_MOTION,
                                                 SHARK_STEERING, WORLD);
            Commands cmd = getCommands(a, sharks_old[i].kin, SHARK_MOTION);
            cmd = avoidSharks(sharks_old[i].kin, cmd,
                              otherSharks(i, sharks_old), SHARK_MOTION,
                              WORLD);
            cmd = safetyFilter(cmd, sharks_old[i].kin, SHARK_MOTION, SAFETY,
                               WORLD);
            sharks_new[i].kin =
                integrate(sharks_old[i].kin, cmd, SHARK_MOTION, dt);
            sharks_new[i].body = updateSharkBody(
                sharks_old[i].body, sharks_new[i].kin, SHARK_BODY, dt);
            sharks_new[i].hunger = sharkUpdateHunger(sharks_old[i], SHARK_HUNTING, dt);
            sharks_new[i].target =
                sharkGetTarget(i, sharks_old, fish_old, grid, SHARK_HUNTING);
        }

        for (Vector2 p : killFish(sharks_new, fish_new, SHARK_HUNTING))
            blood_clouds.push_back(spawnBloodCloud(p));
        ageBloodClouds(blood_clouds, dt, BLOOD);

        BeginDrawing();
        ClearBackground(BLACK);
        drawSeabed(seabed, VIEW);
        for (const Fish &f : fish_new)
            if (!f.dead) {
                drawFish(f.kin, f.tail_phase, f.color, FISH_LOOK, VIEW);
            }
        for (const BloodCloud &c : blood_clouds)
            drawBloodCloud(c, BLOOD, VIEW);
        beginCausticLight(seabed, (float)GetTime());
        for (const Shark &s : sharks_new)
            drawShark(s.body, SHARK_BODY.length, SHARK_LOOK, VIEW);
        EndShaderMode();
        EndDrawing();

        std::swap(fish_old, fish_new);
        std::swap(sharks_old, sharks_new);
    }
    unloadSeabed(seabed);
    CloseWindow();
    return 0;
}
