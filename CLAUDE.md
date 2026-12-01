# Fishes

## Build and test
- Build: `cmake --build build`
- Test: `./build/shark_body_tests`
- Sources live in `src/`, tests in `tests/`. The app is `fishes`.
- Distribution build: `cmake -S distribution -B build-dist`, then `cmake --build build-dist`. Check it with `cmake --build build-dist --target distribution_check`. Test both architectures with `cmake --build build-dist --target distribution_tests`. The release steps are in `docs/releasing.md`.
- Saver probe: `build-dist/arm64/saver_probe`, distribution build only. The releasing steps run it.
- Regenerate the icon: `./build/icon_tool build/Fishes.iconset resources/Fishes.icns`, then commit the `.icns`.

## Rules
- Tuning values live only in `src/config.h`. Exceptions that stay where they are: the shark shape values and `BODY_LINE_POINTS` (in `shark_body`), `SHARK_CONTACT_DISTANCE`, `CLEARANCE_TIE`, the array-sizing counts, the fish outline, and the frame probe's warm-up and timed frame counts (in `frame_probe.cpp`).
- macOS-only code lives in the `native_fullscreen` library (`.mm`), and callers guard it with `#ifdef __APPLE__`. The screensaver is the other exception: the `saver_view` library and the `fishes_saver` module, built only on Apple when the distribution build sets `FISHES_SAVER_RAYLIB`.
- The `simulation` library must not link raylib. It compiles with `-ffast-math -mcpu=native`, so its tests use no infinite values and no NaN checks.
- Tests build their own parameter structs and settings table and derive expectations from them, never from the config. A test that needs the old 30 × 16 m world uses `TEST_WORLD` from `tests/test_support.h`.
- Targets compiled with `-ffast-math` take their CPU flag from `${FISHES_CPU_FLAGS}`. Never hard-code a CPU flag.
- The app links only system libraries plus static raylib and libomp, which the distribution build builds from source. A new library dependency needs a static build there too.
- Simulation test seams: the grid, desired fish acceleration, desired shark acceleration, `getCommands`, the safety filter, and hunting.

## Performance check
Release build. Skip a 20-frame warm-up, then time 700 frames and take the mean frame time. Measure with the fish cap reached (the fish and shark counts follow from the fish cap and the shark ratio; see `docs/glossary.md`). Run `./build/frame_probe` from a Release build. It does the warm-up and timing and prints the mean. Run before and after several times, alternating, because the run-to-run spread is about ±10 %.
