# Split fishes.cpp into modules

## Problem
fishes.cpp is about 1000 lines that mix tuning values, entity types, the spatial grid, steering, control, hunting, all drawing, the seabed, blood clouds and the main loop. Steering, control and hunting have no tests. They read global constants, so they cannot be tested apart from the shipped tuning. Tuning values are spread over fishes.cpp, the motion header (window and world size) and the shark avoidance header.

## Goal
fishes.cpp is split by concern into a simulation module, a drawing module and the main loop. The simulation module is a raylib-free library with tests. Parameters reach functions as parameter structs, and their values live in the config, the one place for tuning. Later user settings can then fill those structs without touching the modules again. The app looks and runs as before, at the same speed, with the same multithreading.

## Requirements

### Structure
- **R1**: All sources, including the existing motion, shark body and shark avoidance modules, live in a `src/` directory. The `fishes` executable and the test executable build from there.
- **R2**: The simulation module contains the entity types (fish, shark, target, hunger), the spatial grid, steering (desired fish and shark acceleration, with wall repulsion, flee, escape turn and flee wall fade), control (`getCommands` and the safety filter) and hunting. It is a static library that does not link raylib, so the link fails if it calls a raylib function. It may use raylib headers for types and inline math, like the shark body module.
- **R3**: The simulation library compiles with `-ffast-math -mcpu=native`, the app's flags. The app and the tests link the same library.
- **R4**: The drawing module contains fish, shark, blood and seabed drawing, the fish tail phase, fish colour, blood clouds (spawning, aging and drawing) and `randomUniform`. The simulation module does not depend on the drawing module.
- **R5**: The main loop keeps window setup, spawning (with raylib's random numbers) and the loop. The fish update stays an OpenMP parallel loop over the fish.

### Parameters and config
- **R6**: No function in the simulation or drawing module reads a tuning value from a global. Tuning values arrive as parameter struct arguments, one struct per concern. Not tuning values: numerical guards (the minimum distance that avoids division by zero), `CLEARANCE_TIE`, and counts that size arrays (blood puffs per cloud, shade steps per side). The counts stay compile-time constants.
- **R7**: The config holds the value of every tuning value from fishes.cpp, the motion and shark body parameter values, the window size and meters per pixel, the world size derived from them, and shark avoidance's horizon, margin and prediction step. Shark avoidance keeps reading those three as plain constants. No other source defines a tuning value. The shark shape values and the body line point count stay in the shark body module. The shark contact distance stays in shark avoidance, because it is a definition, not tuning.
- **R8**: The eat heading angle, today an inline 45°, becomes a named hunting parameter.
- **R9**: Every tuning value keeps the value it has at the commit this cycle starts from. A reviewer checks this against that commit.
- **R10**: The world size is passed as a parameter to steering, control, shark avoidance and the grid. No module reads a global world size. The grid sizes itself at runtime from the world size and its cell size.

### Grid (seam S1)
- **R11**: For any world size, cell size, fish positions inside the world and query point with radius r, the grid visits every fish within distance r of the point exactly once. It may also visit fish farther away.

### Fish steering (seam S2)
Each requirement holds with the weights of all other terms set to zero, and in a state where cruise and alignment vanish (speed at `v_cruise`, no neighbours or neighbours with the same velocity).
- **R12**: Wall repulsion. A fish farther than the wall buffer plus its wall clearance from every wall gets zero. Nearer, the term on each axis points away from the nearer wall on that axis. Its size rises linearly from 0 at the buffer to `W_WALLS` at the wall clearance.
- **R13**: Flee. With one shark whose body line lies within the flee range, a fish behind the shark (the line from the shark's nose toward the fish has no component along the shark's heading) and outside the wall buffer gets an acceleration of size `W_FLEE` (relative tolerance 1e-4). It points away from the nearest point on the shark's body line. With no body line within the flee range, the flee is zero.
- **R14**: Escape turn. For a fish ahead of the shark and outside the wall buffer:
  - At or beyond the escape range, the flee points away from the body line, as in R13 (within 1e-3 rad).
  - Within the escape range, it turns from the away direction toward the break direction, on the fish's side of the shark's path. A closer fish on the same bearing is turned at least as far.
  - Mirroring the fish across the shark's path mirrors the flee.
- **R15**: Flee wall fade. For a fish within the wall buffer of a wall:
  - The flee has a smaller share into that wall than the same fish would have outside the buffer.
  - At the wall clearance, it has no component into the wall.
  - If any component remains, the flee's size is `W_FLEE` (relative tolerance 1e-4). If none remains, for example when it is pushed straight into a wall at the wall clearance, the flee is zero.
- **R16**: Fish schooling.
  - Separation points away from each neighbour within the comfort range and is zero beyond it.
  - Cohesion is `W_COHERENCE` times the mean relative position of the neighbours within sight range.
  - Alignment is (mean neighbour velocity − own velocity) / `T_ALIGN`.
  - Cruise is heading · (`v_cruise` − v) / `T_CRUISE`.
  - Dead fish, the fish itself and fish beyond the sight range are never neighbours.

### Shark steering (seam S3)
- **R17**: Shark separation points away from the nearest point on each other shark's body line within the shark comfort range, measured from the shark's nose. It is zero beyond that range. Wall repulsion is as in R12, with the shark wall buffer.
- **R18**: The chase points toward the target. It is `W_CHASE` · hunger value · (1 − distance / sight range). It is zero with no target or with zero hunger.

### Control (seams S4, S5)
- **R19**: `getCommands`:
  - A desired acceleration toward screen-left of the heading gives `r_cmd > 0`, and toward screen-right gives `r_cmd < 0`.
  - Mirroring the acceleration across the heading negates `r_cmd`.
  - Always |`r_cmd`| ≤ `r_max` and `v_min` ≤ `v_cmd` ≤ `v_max`.
  - Zero desired acceleration gives `r_cmd = 0` and `v_cmd` = v clamped to the limits.
- **R20**: Safety filter.
  - Commands pass unchanged when either turn circle (radius v / `r_max`) clears the walls by at least the margin (v · `T_r` + safety margin), or when the entity heads away from a wall within the buffer.
  - Otherwise it returns `r_cmd = ±r_max` toward the side whose turn circle has more clearance, keeping the current turn direction on a tie, and `v_cmd = min(v_cmd, v_cruise)`.
  - Moving every wall inward by the wall clearance gives the same result as a wall clearance of 0 in a world smaller by twice the clearance on each axis.

### Hunting (seam S6)
- **R21**: Target selection returns the closest live fish within sight range of the shark's nose, or no target (index −1) if there is none.
- **R22**: Hunger. The time since the last meal grows by dt. The hunger value stays unchanged while that time is at most the eat duration. After that it grows by the hunger rate · dt, clamped to [0, 1].
- **R23**: Eating. A shark eats its target when all three hold: the target distance is below the eat distance, the angle between their headings is below the eat heading angle, and the time since the last meal exceeds the eat duration. Eating marks the fish dead, reports its position, and resets the hunger value and time to 0. Otherwise nothing changes.

### Existing tests
- **R24**: All existing tests pass. Two exceptions: the test "the world is 30 by 16 m" is deleted by this spec, and calls to `avoidSharks` are adapted (see the design decisions).

### Performance
Measured by the method in the known-bugs document: a copy of the main loop that prints per-frame times. Settings: 700 frames after a 20-frame warm-up, Release, 4000 fish, 2 sharks, on the same machine. Run once before the split and once after.
- **R25**: At most 1 % of frames (7 of 700) take more than 10 ms.
- **R26**: The mean simulation time per frame, from the start of the fish update to the end of the blood cloud update, is at most 10 % above the run before the split.

## Design decisions
- **Split by concern into simulation, drawing and the main loop.** Reason: you chose it. Each glossary rule lands in one module. Rejected: splitting by entity, because fish flee and shark targeting depend on each other; finer modules, because you preferred two.
- **Hunting (target, hunger, eating) goes in the simulation module.** Reason: it shares the target and hunger types and feeds steering.
- **The fish tail phase and blood clouds go in the drawing module.** Reason: they never affect motion.
- **The shark body stays its own module.** Reason: its body line feeds steering and avoidance, so merging it into drawing would make the simulation depend on drawing.
- **Parameters are passed as structs, and their values live in the config.** Reason: this matches the motion and body parameters. Tests pass their own values, and later user settings only fill the structs. Rejected: globals gathered in one header, because tests would depend on the tuning and user settings would need every function changed again.
- **Parameter structs are defined in the module that uses them, and the config holds their values.** Reason: this matches how motion and body parameters already work.
- **The config is the developer's one place for tuning, not the user settings.** Reason: you want one place to tune, and a short list for users later. Shark shape values stay out: they were approved by eye against a photo, so they are shape, not tuning.
- **Shark avoidance keeps its horizon, margin and step as plain constants, now defined in the config.** Reason: everything you tune is in one file, and nothing new becomes a parameter. Its tests keep using them by name.
- **The world size is a parameter, and the grid is sized at runtime.** Reason: the window size is the setting users most likely want, so a config file must be able to reach it.
- **`avoidSharks` takes the world size. The implementing issue adapts its call sites in existing tests mechanically.** It adds a test world size defined in the test support header and changes no expectation or scenario. Reason: the suite stays green throughout. The reviewer checks that only call sites changed. Rejected: editing them in `/spec`, because the suite would not compile until the signature changes.
- **The simulation library uses the app's flags, `-ffast-math -mcpu=native`, for both the app and the tests.** Reason: same speed as today, and the tests check the code the app runs. Consequence: simulation tests use no infinite parameter values and no NaN checks.
- **Spawning stays with the main loop on raylib's random numbers.** Reason: seeding and the contact probe keep working.
- **The rules stay the same; the bits do not.** Values that used to be constants now arrive at runtime, so float results may differ in the last bits. Bit-identity is not a goal.
- **The main source is named `main.cpp`. The executable keeps the name `fishes`.** Reason: it now holds only the main loop. (My choice.)
- **The performance check is one-off, not a build target.** Reason: you chose it. The method is documented and has worked before.

## Testing approach
- **Seams** (all in the simulation module): S1 grid build and visit; S2 desired fish acceleration; S3 desired shark acceleration; S4 `getCommands`; S5 safety filter; S6 hunting (target selection, hunger update, eating). The main loop is not a seam.
- Each test builds its own parameter values. Expectations are derived from those values, never from the config. Terms are isolated by zeroing the other weights and by choosing states where cruise and alignment vanish, not by infinite time constants.
- R11–R23: unit and property tests at seams S1–S6, as stated in each requirement.
- R1–R5, R6–R10: by build (the simulation library's link fails on a raylib call) and by review of the diff against the starting commit.
- R24: the full test suite.
- R25–R26: the one-off measurement described above. Results are recorded in the handoff.
- **The look is unchanged.** This is intent, not checked by a test. You judge it by eye in the running app.

## Out of scope
- User settings: a config file users edit, or choosing which values they may change.
- Making shark body shape values or shark avoidance values into parameter structs.
- Tests for the drawing module.
- Changing any behaviour or tuning value.
- Moving the main loop out of `main`.
