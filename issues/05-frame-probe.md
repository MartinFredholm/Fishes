# 05: Frame probe
Depends on: 01
Covers: R23

## What to build
Add the frame probe, a build target in the repo. It opens the real fullscreen window like the app and uses layout values that make the fish cap be reached on the display it runs on. It runs the shared frame step from 01 with no frame cap, for a 20-frame warm-up and then 700 timed frames, and prints the fish and shark counts and the mean frame time. See the performance check in the project `CLAUDE.md`.

The probe reuses the app's window, layout and frame step code. It must not copy the main loop.

## Acceptance criteria
- [ ] The `frame_probe` target builds in Release next to `fishes` and doesn't change the `fishes` target.
- [ ] It prints the fish count (equal to the fish cap), the shark count and the mean frame time over the 700 frames.
- [ ] The handoff records 3 Release runs on the development Mac (M1 Pro, built-in display), each with a mean frame time of at most 16.7 ms (R23). If a run exceeds it, report it rather than tuning anything.
