# 03: Control
Depends on: 01
Covers: R19, R20

## What to build
Move `getCommands` and the safety filter from `main.cpp` into the simulation module. The safety filter takes the world size and a safety parameter struct (wall buffer distance and safety margin) instead of reading globals. `CLEARANCE_TIE` stays where it is. Values move to the config unchanged. The wall buffer distance is one config value; issue 04 uses the same value for steering.

Tests at seams S4 and S5, with test-supplied motion parameters, safety parameters and world sizes.

## Acceptance criteria
- [ ] Neither function reads a tuning global or a global world size.
- [ ] R19: sign convention, mirror symmetry, limits on `r_cmd` and `v_cmd`, and the zero-acceleration case.
- [ ] R20: pass-through when clear and when heading away from a wall; full turn toward the side with more clearance, tie keeps the current turn direction, speed capped at `v_cruise`; the wall clearance equivalence.
- [ ] Config values equal the starting commit's.
- [ ] All tests pass.
