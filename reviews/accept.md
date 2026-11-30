## Round 1

**Verdict:** pass

Checked against the working tree on 2026-11-30 (HEAD 28417a5 plus uncommitted changes). Full suite: 148 test cases, 430816 assertions, all pass (144 before the tests added here).

### Requirements
| Requirement | Result | Evidence |
|---|---|---|
| R1 | met | All sources in `src/`; `CMakeLists.txt` builds `fishes` and `shark_body_tests` from there. |
| R2 | met | `src/simulation.cpp` holds entity types, grid, steering, control, hunting. The `simulation` target links only `shark_body` and `motion`; `nm -u build/libsimulation.a` shows no raylib symbols. The test executable links it without raylib. |
| R3 | met | `simulation` compiles with `-ffast-math -mcpu=native` (`compile_commands.json`); `fishes` and `shark_body_tests` both link it. |
| R4 | met | `src/drawing.{h,cpp}` holds fish/shark/blood/seabed drawing, tail phase, fish colour, blood clouds, `randomUniform`. `simulation.{h,cpp}` include nothing from drawing. |
| R5 | met | `src/main.cpp`: window, spawning with `GetRandomValue`/`randomUniform`, loop; fish update is `#pragma omp parallel for`. |
| R6 | met | Every function in `simulation.cpp` and `drawing.cpp` takes its tuning through a params struct or `World`. Remaining constants are guards (`1e-6f`), `CLEARANCE_TIE`, `BLOOD_PUFFS`, `SHARK_SHADE_STEPS_PER_SIDE`, and literals that were inline before the cycle. |
| R7 | met | `src/config.h` holds all fishes.cpp values, motion and body params, `VIEW`, `WORLD = worldSize(VIEW)`, and the three avoidance constants. `shark_avoidance.cpp` reads those as plain constants. Shape values and `BODY_LINE_POINTS` stay in `shark_body`; `SHARK_CONTACT_DISTANCE` stays in `shark_avoidance.h`. |
| R8 | met | `HuntingParams::eat_heading_angle`, config value `45.0f * DEG2RAD`. |
| R9 | met | Every value in `src/config.h` compared by hand with `fishes.cpp`, `motion.h` and `shark_avoidance.h` at a2abe84. All equal. |
| R10 | met | `World` is passed to `desiredFishAcceleration`, `desiredSharkAcceleration`, `safetyFilter`, `avoidSharks` and `Grid::Grid`; the grid sizes `gx`, `gy` at runtime. No module reads `WORLD`; only `main.cpp` does. |
| R11 | met | `tests/grid_tests.cpp` |
| R12 | met | `tests/fish_steering_tests.cpp` (R12 cases) |
| R13 | met | `tests/fish_steering_tests.cpp` (R13 cases) |
| R14 | met | `tests/fish_steering_tests.cpp` (R14 cases) |
| R15 | met | `tests/fish_steering_tests.cpp` (R15 cases) |
| R16 | met | `tests/fish_steering_tests.cpp` (R16 cases) |
| R17 | met | `tests/shark_steering_tests.cpp` (R17 cases) |
| R18 | met | `tests/shark_steering_tests.cpp` (R18 cases); through hunting in `tests/system_tests.cpp` "the target hunting selects…" |
| R19 | met | `tests/control_tests.cpp` (getCommands cases); sign through steering in `tests/system_tests.cpp` "a fish with a shark's body line on its right…" |
| R20 | met | `tests/control_tests.cpp` (safety filter cases, including the wall clearance equivalence) |
| R21 | met | `tests/hunting_tests.cpp`; dead fish not reselected after eating in `tests/system_tests.cpp` |
| R22 | met | `tests/hunting_tests.cpp` |
| R23 | met | `tests/hunting_tests.cpp`; selection → eating in `tests/system_tests.cpp` "a shark eats the fish it selected…" |
| R24 | met | Full suite passes. Diff of pre-existing tests against a2abe84 shows only `avoidSharks` call sites gaining `TEST_WORLD`, one `WORLD_HEIGHT` → `TEST_WORLD.height`, and two new world-size tests. No test named "the world is 30 by 16 m" existed at a2abe84, so there was nothing to delete. |
| R25 | met | Own measurement (see below): 1 and 2 of 700 frames over 10 ms after the split. |
| R26 | met | Own measurement: mean simulation time 1.029 / 1.102 ms after against 1.039 / 1.110 ms before (−1 %). |

**Performance measurement.** Two timed copies of the main loop, built outside the build system with each target's flags from `compile_commands.json` (old: a2abe84 `fishes.cpp` + modules; new: working-tree `src/`). `SetRandomSeed(1)`, 720 frames, the first 20 dropped, frame time from `GetFrameTime()`, simulation time from before the fish update's `omp parallel for` to after the blood cloud update. Release (-O3), 4000 fish, 2 sharks, this machine. Two runs each, alternating old/new:

| Run | Frames > 10 ms | Mean frame [ms] | Mean simulation [ms] |
|---|---|---|---|
| old 1 | 2 | 8.49 | 1.039 |
| new 1 | 1 | 8.46 | 1.029 |
| old 2 | 0 | 8.46 | 1.110 |
| new 2 | 2 | 8.46 | 1.102 |

### Unnecessary comments
None. New comments state units, frames, sources or a non-obvious why; the rest moved unchanged from before the cycle.

### Tests added
- `tests/system_tests.cpp`, suite "simulation seams":
  - Steering → control → integrate: a fish with a real shark body line on its screen-right gets `r_cmd > 0` and moves away; mirrored, `r_cmd < 0` of equal size. Checks the y-down and turn-sign conventions across S2, S4 and `integrate`.
  - Hunting → steering → control: the target that `sharkGetTarget` selects gives a chase from the nose toward that fish, of size `w_chase · (1 − d / sight_range)`, and turns the shark toward it on either side. Checks the `Target::relative_pos` sign and distance between S6 and S3.
  - Selection → eating → selection: a shark eats the fish it selected, reports its position, resets hunger, and does not select the dead fish again.
  - `otherSharks` → `avoidSharks`: every other shark's kinematics and body line, never the shark itself.

### Earlier findings
None; this is the first round.
