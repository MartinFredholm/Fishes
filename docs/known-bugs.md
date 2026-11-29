# Known bugs

## Sharks stutter: about 1 frame in 12 takes two to three times as long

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

**Not yet known: which stage spikes in the slow frames.** Candidates, none confirmed:
1. **Fish steering.** The OpenMP loop over `desiredFishAcceleration` could take longer when fish bunch up and grid cells hold more neighbours, or when worker threads wake up late.
2. **Drawing the fish.** Each frame sends 4,000 × 30 vertices through raylib's immediate-mode batch, which may flush several times per frame.
3. **Frame presentation.** `main` calls `SetTargetFPS(GetMonitorRefreshRate(...))` and also enables `FLAG_VSYNC_HINT`. raylib's own frame-limiting wait combined with vsync can miss a refresh when the frame finishes just after the deadline. The display then waits a whole extra refresh (8.3 ms), which fits the 14–17 ms frames. The 22–28 ms frames would need a second miss or a slow CPU frame.

**Next step.** Time the three stages separately each frame (simulation, building the draw batch, `EndDrawing`), and log them with dt for the slow frames. To test candidate 3 on its own, compare one run with `SetTargetFPS(0)` and vsync on against one with `SetTargetFPS` as now and vsync off.

**How to reproduce the measurement.** In a copy of `fishes.cpp`, print `dt` once per frame just before the `std::swap` calls at the end of the main loop. Run for 6 s and bucket the values. Do not measure in the project build. Printing every frame adds a little time per frame.
