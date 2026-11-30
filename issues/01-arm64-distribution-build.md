# 01: arm64 distribution build, end to end
Depends on: none
Covers: R2, R3, R7, R8 (except the icon file), R9, R10, R11 (arm64), R12, R13, R14 (checks for these)

## What to build
The thinnest path from source to a downloadable `.zip`, for arm64 only. See `docs/spec.md`.

1. Prefactor the development build: replace the hard-coded `-mcpu=native` in every target with one cache variable whose default is `-mcpu=native`. The development build must not change (R7).
2. Set the CMake project version to `0.1.0`.
3. Add the distribution build as a superbuild in its own directory. It builds raylib 6.2 and libomp (from a pinned LLVM release) from source, static only, with a deployment target of macOS 11.0. Then it configures and builds this project for arm64 against those libraries, with the deployment target 11.0, in its own per-architecture build directory. Keep `-mcpu=native` out of the arm64 slice already if it is easy; issue 02 owns R4.
4. Assemble `Fishes.app` with the `Info.plist` of R8 (no icon yet), sign ad hoc, and zip it with `ditto` as `Fishes-<version>.zip` (R12).
5. Add the distribution check target (R14) with the checks for R2, R3, R8 (without the icon), R9, R10, R12 and R13. Structure it so issues 02 and 03 add checks easily.
6. Launch the app by eye (R11, arm64): native fullscreen, full pixel density, settings file read and written at the usual path.

The libomp build is the main risk. If it cannot build with a macOS 11.0 target after a couple of genuine attempts, stop and report.

## Interfaces
- Development CMake: cache string `FISHES_CPU_FLAGS`, default `-mcpu=native`, used by every target that had `-mcpu=native`.
- Distribution build: `cmake -S distribution -B build-dist` then `cmake --build build-dist` produces `build-dist/Fishes.app` and `build-dist/Fishes-<version>.zip`.
- Per-architecture project build in `build-dist/<arch>/`, containing its own `shark_body_tests` and `frame_probe`. Issue 02 adds `x86_64`.
- Distribution check: `cmake --build build-dist --target distribution_check`. Prints each check with pass or fail; non-zero exit if any fails.
- Version: `project(Fishes VERSION X.Y.Z ...)` is the single source.

## Acceptance criteria
- [ ] `cmake --build build` and `./build/shark_body_tests` work as before and the tests pass; the dev `fishes` binary's compile flags are unchanged.
- [ ] The distribution build runs from a clean `build-dist` and produces `Fishes.app` and `Fishes-0.1.0.zip`.
- [ ] The distribution check passes, and covers: minimum macOS 11.0 in the executable and in every object of the static raylib and libomp archives (R2); only `/usr/lib` and `/System/Library` dependencies (R3); every `Info.plist` key of R8 except the icon (R8); bundle contents are the executable and `Info.plist` only (R9); `codesign --verify --deep --strict` succeeds on the built app and on the app unzipped from the `.zip` (R10, R12); a `vX.Y.Z` tag on `HEAD` that differs from the project version fails the check (R13).
- [ ] Each check is shown to fail on a deliberately broken input at least once during development (for example a wrong tag or a missing plist key), so it is known to detect what it claims.
- [ ] `build-dist/arm64/shark_body_tests` passes.
- [ ] The arm64 app, launched from Finder, reaches fullscreen at full pixel density and reads the settings file (R11). Confirmed by you.
