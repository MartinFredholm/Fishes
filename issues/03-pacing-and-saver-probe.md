# 03: Frame pacing and the saver probe
Depends on: 01, 02
Covers: R2 (probe printout), R4, R5, R6

## What to build
- **Frame pacing:** the saver paces its own frames to the main display's maximum refresh rate. The host's animation timer ticks every 1 ms, and a frame is drawn only when its period has passed. See the spec's design decision on pacing.
- **Saver probe:** a `saver_probe` target, built in the distribution build next to the saver, that links the saver view library. It runs the real view in a window:
  - at the main display's full-screen size, with the fish cap forced as `frame_probe` does
  - at the thumbnail size, 143 × 80 pt

  For each run it prints:
  - the fish and shark counts and the scale, with `screenLayout`'s values for comparison (R2)
  - the render size and the backing size, with pass or FAIL (R4)
  - the frames per second against the refresh rate, with pass or FAIL (R6)
  - the mean frame time after the 20-frame warm-up, over 700 timed frames, with pass or FAIL (R5)

## Interfaces
- A view property that forces the fish cap, used only by the probe.

## Acceptance criteria
- [ ] `saver_probe` builds in the distribution build, and not in the development build.
- [ ] Three runs on the built-in display. Each shows:
  - full-screen mean frame time below 16.7 ms
  - frames per second at most 1.05 × the refresh rate, for both sizes
  - thumbnail frames per second at least 0.9 × the refresh rate
  - render size equal to the backing size, for both sizes
  - counts and scale equal to `screenLayout`'s
- [ ] In the real saver host, the thumbnail and full screen look smooth, by eye.
