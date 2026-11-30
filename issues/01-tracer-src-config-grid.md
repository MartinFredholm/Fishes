# 01: Tracer: src/, config and a simulation library with the grid
Depends on: none
Covers: R1, R3, R11; part of R2, R6, R7, R10, R24

## What to build
The thinnest path through the new structure. See the spec's Requirements (Structure, Parameters and config, Grid) and Design decisions.

1. **Before any code moves**, do the R26 "before" run by the method in `docs/known-bugs.md`, on the starting commit. Record late-frame counts (> 10 ms) and the mean simulation time per frame (start of the fish update to the end of the blood cloud update) in the handoff. Issue 07 compares against these numbers. Measure in a copy; do not commit the timing code.
2. Move all sources, including the motion, shark body and shark avoidance modules, to `src/`. Rename `fishes.cpp` to `main.cpp`; the executable stays `fishes`. Update CMake. Tests stay in `tests/`.
3. Create the config and the simulation library. The library compiles with `-ffast-math -mcpu=native`, links no raylib (raylib headers only, like the shark body library), and the app and the test executable both link it.
4. Move the entity types (fish, shark, target, hunger) and the grid into the simulation module. The grid is sized at runtime from the world size and its cell size. Their values (world size, grid cell size) live in the config.
5. Grid tests at seam S1. Test-supplied world sizes and cell sizes, not the config's.

The world and window globals in the motion header stay for now; other code still reads them. Issue 07 removes them.

## Interfaces
- `struct World { float width; float height; };` [m], world frame, y down, origin at the top-left corner.
- The grid is constructed from a `World` and a cell size [m]. It keeps today's `build(fish)` and `forFishInCellsAround(point, radius, f)` calls.
- The config provides `WORLD` (derived from window size and meters per pixel) and the grid cell size. Later issues add their parameter values to the config the same way.

## Acceptance criteria
- [ ] The handoff records the "before" late-frame counts and the mean simulation time per frame.
- [ ] All sources are in `src/`; `fishes` and the tests build; the app runs.
- [ ] The simulation library has `-ffast-math -mcpu=native` and does not link raylib.
- [ ] R11 holds for several world sizes, cell sizes and radii, including query points near every edge and corner, and radii larger than the world.
- [ ] Grid tests use no infinite values and no NaN checks.
- [ ] The world size and the grid cell size keep their current values (30 × 16 m, 1 m).
- [ ] All existing tests pass.
