# 07: Finish: avoidance takes the world size, old globals removed, performance after
Depends on: 02, 03, 04, 05, 06
Covers: R9, R10, R24, R25, R26; the rest of R6 and R7

## What to build
1. `avoidSharks` takes the world size instead of reading globals. Adapt its call sites in the existing tests mechanically: add a test world size defined in the test support header, and change no expectation or scenario (spec, Design decisions). The test that places a shark relative to the world height uses the test world size.
2. Move the shark avoidance horizon, margin and prediction step to the config as plain constants. Avoidance keeps reading them by name; its tests keep using them by name. The contact distance stays in shark avoidance.
3. Delete the world and window globals from the motion header. `CLEARANCE_TIE` stays.
4. Check that no source other than the config defines a tuning value (except the shark shape values and the body line point count) and that every value equals the starting commit's.
5. Do the R25/R26 "after" run with the same method and settings as issue 01's "before" run. Record both in the handoff.

## Acceptance criteria
- [ ] No module reads a global world size; the motion header has no world or window constants.
- [ ] In the existing tests, only `avoidSharks` call sites and the world-height reference changed.
- [ ] The config holds every tuning value; a value-by-value check against the starting commit is in the handoff.
- [ ] R25: at most 7 of 700 frames over 10 ms.
- [ ] R26: mean simulation time per frame at most 10 % above issue 01's "before" run.
- [ ] All tests pass.
