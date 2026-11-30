# Known bugs

## In-range user settings can make the world smaller than a shark

**Status.** Open. Found in the reviews of issues 02 and 03 of cycle macos-fullscreen (2026-11-30). Not fixed.

**Symptom.** With `fish_cap = 100` and `fish_density = 30`, both in range, the app starts with `scale 0.0015 m/pt, 100 fish, 1 sharks`. The world is about 2.3 × 1.5 m, smaller than the 3 m shark, and the 1 m spawn margin gives an inverted spawn range in y.

**Hazard.** Shrinking the window to its minimum size gives a world of about 0.9 × 0.6 m. `offsetInside` (keep inside) then calls `std::clamp` with lo > hi, which is undefined behaviour. Not seen to crash in a 6 s run.

**Cause.** The minimum window size assumes the default scale. The user settings ranges, or the layout, have no lower bound on the world size.

# Fixed

## Sharks stutter: about 1 frame in 12 takes two to three times as long

**Status.** Fixed on 2026-11-30 by turning off vsync. Confirmed smooth by eye.

**Symptom.** The sharks look like they run at about 30 fps, while the fish look smooth. The average frame rate is about 108 fps on a 120 Hz display, so the average does not show the problem.

**What happens.** Most frames take 8.5 ms (one 120 Hz refresh). About 7–8 % take 14–28 ms, so the frame misses one to two display refreshes. Because dt follows the real frame time, a shark moves two or three frames' worth of distance in that frame. A large, smooth, steadily moving shape like a shark shows that as a visible jump. Thousands of small, wiggling fish hide it.

Measured on 2026-11-29 (Apple M1 Pro, 120 Hz, `N_FISH = 4000`, `N_SHARKS = 2`, Release build), about 530 frames per run after a 20-frame warm-up:

| Build | 8–10 ms | 10–12 ms | 14–18 ms | 22–28 ms |
|---|---|---|---|---|
| Commit 761d9d0 | 499 | 3 | 20 | 15 |
| Working tree with shark lighting and eye bumps | 487 | 1 | 23 | 20 |

A typical stretch of frame times, in ms: `8.5 8.5 8.5 8.4 14.4 8.5 9.1 15.7 8.5 8.5 8.5`. The slow frames come singly or in pairs, a few tenths of a second apart, with no fixed period.

**Ruled out.**
- **The shark body animation.** Logging every spine node and every left outline point of one shark per frame showed each one moving an even step every frame. The frame-to-frame velocity deviation is below 0.01 m/s, with no stalls. The nose speed tracks `kin.v` (about 1.0 m/s) every frame. The body is rebuilt from the nose path every frame. Nothing in it updates at a lower rate.
- **The shark drawing.** A 4 s CPU profile (`sample`) puts `drawShark` at 8 of about 3,000 main-thread samples (about 0.3 %).
- **The shark lighting and eye-bump changes.** Commit 761d9d0, from before them, stutters the same way.

**Where the time goes** (same profile, main thread): `DrawTriangleStrip` drawing the fish, about 1,600 samples, mostly in raylib's `rlVertex3f`, plus `EndDrawing` at about 730. On the OpenMP worker threads, `desiredFishAcceleration` dominates the CPU work.

**Cause: the vsync swap in `EndDrawing`.** Measured on 2026-11-30 by timing each stage per frame. Simulation (about 1 ms) and building the draw batch (about 5.2 ms) take the same time in fast and slow frames. All of the extra time is in `EndDrawing`: about 2 ms normally, 10–18 ms in slow frames. It happens only with vsync on. About 6.5 ms of the 8.3 ms budget goes before the swap, so a small delay misses a refresh. raylib's `SetTargetFPS` wait on top of vsync makes some frames miss two refreshes.

| Config (700 frames each) | < 10 ms | 12–18 ms | 18–30 ms |
|---|---|---|---|
| vsync + `SetTargetFPS(120)` | 652 | 27 | 21 |
| vsync, `SetTargetFPS(0)` | 614 | 85 | 0 |
| No vsync, `SetTargetFPS(120)` | 699 | 0 | 0 |
| Neither | 700 | 0 | 0 |

Not measured: GPU time, so why the swap misses is a guess.

**Fix.** `FLAG_VSYNC_HINT` removed; `SetTargetFPS` paces the frames. Possible side effect: frames average 8.46 ms against an 8.33 ms refresh, so one frame may repeat about every 0.5 s. Not seen when checked by eye.

**How to reproduce the measurement.** In a copy of `fishes.cpp`, print `dt` once per frame just before the `std::swap` calls at the end of the main loop. Run for 6 s and bucket the values. Do not measure in the project build. Printing every frame adds a little time per frame.
