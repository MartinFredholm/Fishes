# 04: Fish steering
Depends on: 01
Covers: R12, R13, R14, R15, R16

## What to build
Move the desired fish acceleration and its helpers (wall repulsion, flee wall fade, escape turn) from `main.cpp` into the simulation module. It takes the world size and a fish steering parameter struct instead of globals: sight, comfort and flee ranges, escape range, break angle, wall buffer distance, the weights and time constants it uses. Values move to the config unchanged; the escape range stays derived from the shark's turn radius at top speed, and the wall buffer distance is the same config value issue 03 uses.

Keep the wall helpers usable by shark steering (issue 05), which needs wall repulsion with its own buffer distance.

Tests at seam S2. Isolate terms by setting the other weights to zero and choosing states where cruise and alignment vanish (see the spec's Testing approach). Shark body lines in tests come from the shark body module (seed a body), not hand-made unless a test needs a specific shape.

## Interfaces
- Wall repulsion remains callable from the simulation module with a position, a wall clearance, a buffer distance and the world size. Issue 05 uses it.

## Acceptance criteria
- [ ] The function reads no tuning global and no global world size.
- [ ] R12–R16 each have tests, as stated in the spec.
- [ ] Dead fish, the fish itself and fish beyond sight range are never neighbours.
- [ ] Tests use no infinite parameter values and no NaN checks.
- [ ] Config values equal the starting commit's.
- [ ] The fish update in `main.cpp` is still an OpenMP parallel loop.
- [ ] All tests pass.
