# 02: Universal: add x86_64 and join with lipo
Depends on: 01
Covers: R1, R4, R5, R6, R11 (x86_64), R14 (complete)

## What to build
Extend the distribution build from issue 01 to both architectures. See `docs/spec.md`.

1. Build raylib, libomp and the project a second time for x86_64, in `build-dist/x86_64/`, with `-march=ivybridge` (R4). Set the arm64 slice to `-mcpu=apple-m1`. Both through `FISHES_CPU_FLAGS`.
2. Join the two `fishes` executables with `lipo` into the bundle's executable, before signing.
3. Run the test suite for both architectures: arm64 natively, x86_64 with `arch -x86_64` (R5). Make it one command or target of the distribution build.
4. Add the checks for R1 (exactly arm64 and x86_64) and R4 (no `-mcpu=native` or `-march=native` in either slice's compile commands) to the distribution check. Extend R2's check to both slices.
5. Measure R6: the arm64 `frame_probe` from `build-dist/arm64/`, three runs, on the built-in display.
6. Launch the x86_64 slice by eye under Rosetta (R11).

## Acceptance criteria
- [ ] The distribution check passes with the R1 and R4 checks added, and each new check is shown to fail on a deliberately broken input once.
- [ ] Both slices declare a minimum macOS of 11.0.
- [ ] The test suite passes for arm64 and for x86_64 under Rosetta.
- [ ] Three runs of the arm64 distribution `frame_probe` each report a mean below 16.7 ms with the fish cap reached; the three values are in the handoff.
- [ ] The x86_64 app, launched with `arch -x86_64`, reaches fullscreen with fish and sharks. Confirmed by you.
- [ ] The development build is unchanged (R7).
