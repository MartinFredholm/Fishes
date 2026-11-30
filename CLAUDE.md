# Fishes

## Build and test
- Build: `cmake --build build`
- Test: `./build/shark_body_tests`
- Sources live in `src/`, tests in `tests/`. The app is `fishes`.

## Rules
- Tuning values live only in `src/config.h`. Exceptions that stay where they are: the shark shape values and `BODY_LINE_POINTS` (in `shark_body`), `SHARK_CONTACT_DISTANCE`, `CLEARANCE_TIE`, the array-sizing counts, the fish outline, and the frame probe's warm-up and timed frame counts (in `frame_probe.cpp`).
- macOS-only code lives in the `native_fullscreen` library (`.mm`), and callers guard it with `#ifdef __APPLE__`.
- The `simulation` library must not link raylib. It compiles with `-ffast-math -mcpu=native`, so its tests use no infinite values and no NaN checks.
- Tests build their own parameter structs and settings table and derive expectations from them, never from the config. A test that needs the old 30 × 16 m world uses `TEST_WORLD` from `tests/test_support.h`.
- Simulation test seams: the grid, desired fish acceleration, desired shark acceleration, `getCommands`, the safety filter, and hunting.

## Performance check
Release build. Skip a 20-frame warm-up, then time 700 frames and take the mean frame time. Measure with the fish cap reached (the fish and shark counts follow from the fish cap and the shark ratio; see `docs/glossary.md`). Run `./build/frame_probe` from a Release build. It does the warm-up and timing and prints the mean. Run before and after several times, alternating, because the run-to-run spread is about ±10 %.
