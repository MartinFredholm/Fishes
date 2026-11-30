# 05: Shark steering
Depends on: 04
Covers: R17, R18

## What to build
Move the desired shark acceleration and the helper that lists the other sharks from `main.cpp` into the simulation module. It takes the world size and a shark steering parameter struct instead of globals: shark comfort range, shark wall buffer distance, the separation and chase weights, and the sight range used by the chase fall-off. Values move to the config unchanged. Wall repulsion comes from issue 04's helper.

Tests at seam S3, isolating terms as in issue 04.

## Acceptance criteria
- [ ] The function reads no tuning global and no global world size.
- [ ] R17: separation from the nearest point of each other shark's body line, measured from the nose, zero beyond the comfort range; wall repulsion with the shark wall buffer.
- [ ] R18: chase size `W_CHASE` · hunger · (1 − distance / sight range), toward the target; zero with no target or zero hunger.
- [ ] Tests use no infinite parameter values and no NaN checks.
- [ ] Config values equal the starting commit's.
- [ ] All tests pass.
