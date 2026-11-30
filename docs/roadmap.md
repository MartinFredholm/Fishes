# Roadmap: Fishes as a downloadable program and screensaver

Goal: friends download Fishes from GitHub and use it in two ways, in standalone mode to show someone, and in screensaver mode as their installed screensaver. It fills the screen at the screen's native size and pixel density. macOS comes first and is finished end to end before Windows.

Cycle order, decided 2026-11-30:

1. macOS fullscreen in standalone mode: `docs/cycles/01-macos-fullscreen.md`
2. macOS release, a downloadable standalone app on GitHub: `docs/cycles/02-macos-release.md`
3. macOS `.saver` for screensaver mode, added to the release: `docs/cycles/03-macos-saver.md`
4. Windows, with build, fullscreen, `.scr` and release: `docs/cycles/04-windows.md`. This needs a Windows machine for testing, which you don't have yet.

Each cycle starts with `/discuss`, reading this file and its own cycle file. When a cycle closes, its file is deleted and this list is updated. The facts below were found during the discussion on 2026-11-30. Lines marked *unverified* are from memory and must be checked before they shape a decision.

## Facts that apply to every cycle

- The program has no asset files. The seabed is generated with `GenImagePerlinNoise` and `GenImageColor`, and the caustics shader is compiled from a string (`LoadShaderFromMemory`). A release only has to ship the binary and the libraries it links.
- Dependencies: raylib 6.2 from Homebrew and OpenMP through Homebrew's `libomp` (see `CMakeLists.txt`).
- `simulation`, `drawing` and `fishes` compile with `-mcpu=native`. A binary built that way can crash on a CPU other than the one that built it.
- The raylib call `ToggleBorderlessWindowed()` changed the macOS display mode in a test on 2026-11-30, and the terminals resized. The cause is probably that it attaches the window to the monitor (`glfwSetWindowMonitor`), but that's *unverified*. Don't use it on macOS.
- The display tested here is the built-in Retina screen: 3024 × 1964 pixels, which macOS presents as 1512 × 982 points. With `FLAG_WINDOW_HIGHDPI`, raylib reports sizes in points and renders at the full pixel density.
- `N_FISH = 4000` today. Cycle 1 replaces the fixed count with fish density, fish cap and shark ratio (see `docs/glossary.md`).

## Deferred, no cycle yet

- **Live reloading of user settings:** the behaviour weights apply while the app runs, without a restart. Cycle 1 applies every setting at the next start.
- **Settings UI:** a native way to change user settings instead of editing the file. On macOS this could be the `.saver` options sheet, on Windows the `.scr` `/c` dialog.
- **Faster fish drawing:** drawing the fish costs about 1.3 ms per 1000 fish on one core (see the stress test in `docs/cycles/01-macos-fullscreen.md`). Faster drawing, for example instanced, would allow a higher fish cap.
- **User settings location on other platforms:** the macOS `.saver` runs in a sandboxed host and may not see `~/Library/Application Support` (*unverified*). Windows needs its own location.
