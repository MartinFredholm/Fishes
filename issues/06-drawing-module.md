# 06: Drawing module
Depends on: 01
Covers: R4, R5; the drawing part of R6 and R7

## What to build
Move everything that only affects the look from `main.cpp` into a drawing module (see the glossary): fish drawing, fish tail phase, fish colour, shark drawing and lighting, blood clouds (spawning, aging, drawing), the seabed (sand texture and caustics) and `randomUniform`. Group the drawing values into parameter structs per concern (fish look, shark look, blood, seabed, view: window size and meters per pixel) and put the values in the config. Blood puffs per cloud and shade steps per side stay compile-time constants because they size arrays.

`main.cpp` keeps window setup, spawning (raylib random numbers) and the loop. The simulation module must not depend on the drawing module.

No tests: the drawing is judged by eye.

## Acceptance criteria
- [ ] No drawing function reads a tuning global.
- [ ] The simulation module does not include or link the drawing module.
- [ ] `main.cpp` holds only window setup, spawning and the loop; the fish update is still an OpenMP parallel loop.
- [ ] Config values equal the starting commit's.
- [ ] The app builds and runs; the user confirms the look is unchanged.
- [ ] All tests pass.
