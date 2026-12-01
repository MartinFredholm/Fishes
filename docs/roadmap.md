# Roadmap: Fishes as a downloadable program and screensaver

Goal: friends download Fishes from GitHub and use it in two ways, in standalone mode to show someone, and in screensaver mode as their installed screensaver. It fills the screen at the screen's native size and pixel density. macOS comes first and is finished end to end before Windows.

Cycle order, decided 2026-11-30:

1. macOS fullscreen in standalone mode: done, closed on 2026-11-30. Its plan, spec and reviews are in git history (`git log --grep macos-fullscreen`).
2. macOS release, a downloadable standalone app on GitHub: done, closed on 2026-12-01. Its spec and reviews are in git history (`git log --grep macos-release`). The release steps are in `docs/releasing.md`.
3. macOS `.saver` for screensaver mode, added to the release: done, closed on 2026-12-01. Its spec and reviews are in git history (`git log --grep macos-saver`). The saver's install steps are in the README, and its release checks are in `docs/releasing.md`.
4. Windows, with build, fullscreen, `.scr` and release: `docs/cycles/04-windows.md`. This needs a Windows machine for testing, which you don't have yet.

Each cycle starts with `/discuss`, reading this file and its own cycle file. When a cycle closes, its file is deleted and this list is updated. The facts below were found during the discussion on 2026-11-30. Lines marked *unverified* are from memory and must be checked before they shape a decision.

## Facts that apply to every cycle

- The program has no asset files. The seabed is generated with `GenImagePerlinNoise` and `GenImageColor`, and the caustics shader is compiled from a string (`LoadShaderFromMemory`). A release only has to ship the binary and the libraries it links.
- Dependencies: raylib 6.2 from Homebrew and OpenMP through Homebrew's `libomp` (see `CMakeLists.txt`).
- `simulation`, `drawing` and `fishes` compile with `-mcpu=native`. A binary built that way can crash on a CPU other than the one that built it.
- The raylib call `ToggleBorderlessWindowed()` changed the macOS display mode in a test on 2026-11-30, and the terminals resized. The cause is probably that it attaches the window to the monitor (`glfwSetWindowMonitor`), but that's *unverified*. Don't use it on macOS.
- The display tested here is the built-in Retina screen: 3024 × 1964 pixels, which macOS presents as 1512 × 982 points. With `FLAG_WINDOW_HIGHDPI`, raylib reports sizes in points and renders at the full pixel density.
- The fish and shark counts come from the screen layout: fish density, fish cap (default 9000) and shark ratio (see `docs/glossary.md`).
- Performance is measured with `./build/frame_probe` (see the project `CLAUDE.md`). With the fish cap of 9000 reached, it gave a mean frame time of about 14.5 ms on the M1 Pro built-in display (2026-11-30). The limit is 16.7 ms and the run-to-run spread is about ±10 %, so the margin is small.
- The macOS-only code is the `native_fullscreen` library, behind `#ifdef __APPLE__`. The non-Apple build has never been compiled.

## Deferred, no cycle yet

- **Live reloading of user settings:** the behaviour weights apply while the app runs, without a restart. Today every setting applies at the next start.
- **Settings UI:** a native way to change user settings instead of editing the file. On macOS this could be the `.saver` options sheet, on Windows the `.scr` `/c` dialog.
- **Faster fish drawing:** drawing the fish costs about 1.3 ms per 1000 fish, mostly on one core. Stress test on 2026-11-30: M1 Pro, Release, no frame cap, a 1500 × 800 window with the scale raised to match each world area. The whole frame took 6.8 ms at 4000 fish, 10.7 ms at 7000, 18.4 ms at 12,400 and 24.4 ms at 16,600. The simulation was 0.9–3.9 ms of that. Faster drawing, for example instanced, would allow a higher fish cap.
- **User settings location on Windows:** Windows needs its own location. On macOS the `.saver` reads the app's file read-only from the user's real home, because its host's `$HOME` is a sandbox container (verified 2026-12-01).
- **One world across all displays:** in screensaver mode, one world spanning every display instead of the main display only. Needs a second monitor to test.
