# 02: Hunting
Depends on: 01
Covers: R8, R21, R22, R23

## What to build
Move hunting (target selection, hunger update, eating) from `main.cpp` into the simulation module, as described in the glossary under Hunting. It takes a hunting parameter struct instead of reading globals: sight range, hunger rate, eat distance, eat duration and the eat heading angle (today an inline 45°). The values move to the config unchanged. `main.cpp` calls the moved functions with the config's values.

Tests at seam S6. Each test builds its own hunting parameters, and expectations are derived from them.

## Acceptance criteria
- [ ] No hunting function reads a tuning global; the eat heading angle is a named parameter (R8).
- [ ] R21: closest live fish within sight wins; dead fish and fish beyond sight range are ignored; none gives index −1.
- [ ] R22: hunger value unchanged up to the eat duration, then grows by rate · dt, clamped to [0, 1]; time always grows by dt.
- [ ] R23: eating happens only when all three conditions hold, and each condition alone blocking it is tested. Eating marks the fish dead, reports its position and resets hunger value and time.
- [ ] Config values equal the starting commit's.
- [ ] All tests pass.
