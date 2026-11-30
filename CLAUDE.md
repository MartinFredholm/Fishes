# Fishes

## Build and test
- Build: `cmake --build build`
- Test: `./build/shark_body_tests`
- Sources live in `src/`, tests in `tests/`. The app is `fishes`.

## Rules
- Tuning values live only in `src/config.h`. Exceptions that stay where they are: the shark shape values and `BODY_LINE_POINTS` (in `shark_body`), `SHARK_CONTACT_DISTANCE`, `CLEARANCE_TIE`, the array-sizing counts and the fish outline.
- The `simulation` library must not link raylib. It compiles with `-ffast-math -mcpu=native`, so its tests use no infinite values and no NaN checks.
- Tests build their own parameter structs and derive expectations from them, never from the config. A test that needs the old 30 × 16 m world uses `TEST_WORLD` from `tests/test_support.h`.
- Simulation test seams: the grid, desired fish acceleration, desired shark acceleration, `getCommands`, the safety filter, and hunting.

## Performance check
Use the method in `docs/known-bugs.md`: 700 frames after a 20-frame warm-up, Release, 4000 fish, 2 sharks. Run before and after several times, alternating, because the run-to-run spread is about ±10 %.
