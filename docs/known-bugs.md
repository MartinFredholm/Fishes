# Known bugs

## In-range user settings can make the world smaller than a shark

**Status.** Open. Found in the reviews of issues 02 and 03 of cycle macos-fullscreen (2026-11-30). Not fixed.

**Symptom.** With `fish_cap = 100` and `fish_density = 30`, both in range, the app starts with `scale 0.0015 m/pt, 100 fish, 1 sharks`. The world is about 2.3 × 1.5 m, smaller than the 3 m shark, and the 1 m spawn margin gives an inverted spawn range in y.

**Hazard.** Shrinking the window to its minimum size gives a world of about 0.9 × 0.6 m. `offsetInside` (keep inside) then calls `std::clamp` with lo > hi, which is undefined behaviour. Not seen to crash in a 6 s run.

**Cause.** The minimum window size assumes the default scale. The user settings ranges, or the layout, have no lower bound on the world size.

# Fixed

## The lock screen is black after the saver, from the second session on

**Status.** Fixed on 2026-12-18 by hiding the windows of older sessions. Confirmed by eye in three idle sessions in a row in one host: the wallpaper showed each time. Found on 2026-12-15 in release 0.2.1 on macOS 15.7.9. Present since the saver first shipped (0.2.0).

**Symptom.** The saver starts and locks the screen. On wake, the lock screen behind the password box is black instead of the desktop wallpaper. With a fresh saver host, the first session shows the wallpaper. Every later session in the same host shows black.

**What happens.** When the saver starts, loginwindow logs "Screen saver IS running dont tell luiframework to use desktop layer". The lock screen then draws over the saver host's windows, not over the wallpaper. This happens for idle starts and for other starts, such as a hot corner.

The host process, `legacyScreenSaver`, is not ours. macOS keeps it running across sessions until logout, restart or memory pressure. One host served about nine sessions over a day. Each session gets a new full-screen window with a new Fishes view, and the old windows are never closed. A window query after three sessions (`CGWindowListCopyWindowInfo`) found three windows: full screen, alpha 1, off screen while unlocked. The two old ones were at window level 0. Their views never get raylib back, so `drawRect:` fills them black.

**Cause.** On wake, the host hides only the current session's window. The older windows stay on screen behind the password box, opaque and black.

**Ruled out.** The current view painting black on `com.apple.screensaver.willstop` alone. It does that in the first session too, and the first session shows the wallpaper.

**Not verified.**
- That the old windows are on screen during the lock screen. The window list cannot show it (see below). Hiding them fixed the bug, which supports the cause.
- With more than one display: the old windows on other displays are never the newest view, so they are not hidden.

**How to reproduce.** `killall legacyScreenSaver`. Let the saver start on idle, wake the Mac: wallpaper. Unlock and repeat: black. Preview does not lock, so it does not show the bug. On 2026-12-18, `open -a ScreenSaverEngine` did lock the screen, against what this entry first said.

**Fix.** When a new full-screen view starts, the previous newest view calls `orderOut:` on its window, so only the current session's window is left. The host hides that one on wake, as it does in the first session. The first test of the fix was blocked, because the full-screen saver had turned black (see "The full-screen saver is black"). A restart cleared that.

**Seen on 2026-12-18.** The full-screen window is not shown directly. WallpaperAgent shows it in its own `WallpaperScreenSaverWindow`. The host's window has class `NSServiceViewControllerWindow`. While the current session runs, it sits at level −2147483625 and counts as off screen. When the next session starts, it drops to level 0. One host had 18 such windows. The window list cannot show whether the old windows are behind the lock screen, because the host's windows never count as on screen.

## The full-screen saver is black: it draws, but nothing reaches the screen

**Status.** Gone after a restart on 2026-12-18. Found the same day on macOS 15.7.9. No code change. The likely cause is a stuck state in WallpaperAgent or loginwindow, not Fishes. If it comes back, restart first.

**Symptom.** When the saver starts, the screen goes black instead of showing fish. The released 0.2.1, a build of HEAD and builds with debug logging all behave the same. The System Settings thumbnail shows fish. Built-in Apple savers run normally. On 2026-12-15 the same Mac showed fish.

**What happens.** Logging in the view (`os_log`, in a build outside the project) showed a normal run: one full-screen view, 1512 × 982 pt, on the main display. It takes raylib at once and draws about 120 frames per second until the stop. The host's window reports `occlusionState` 8192, without the visible bit. The thumbnail's window reports 8194, with it. A 0 % CPU reading for the hosts in one run was taken while System Settings was open, so it is not reliable.

**Ruled out.**
- The fix tried for the lock screen bug: the black screen also shows without it.
- The settings file: unchanged since 2026-12-03, and the values are in range. No crash reports.
- A macOS update: none since the bug was last seen working.
- A window-list logger that ran during the first tests: the screen was still black after it stopped.
- Making the GL view layer-backed (`wantsLayer = YES`): it already is (`_NSOpenGLViewBackingLayer`), and it stayed black.

**Cause.** Unknown. A restart cleared it. WallpaperAgent had been running since before the first black screen. It mirrors the host's window, which is hidden, so the guess is that this mirroring got stuck. Not verified.

## Sharks stutter: about 1 frame in 12 takes two to three times as long

**Status.** Fixed on 2026-11-30 by turning off vsync. Confirmed smooth by eye.

**Symptom.** The sharks look like they run at about 30 fps, while the fish look smooth. The average frame rate is about 108 fps on a 120 Hz display, so the average does not show the problem.

**What happens.** Most frames take 8.5 ms (one 120 Hz refresh). About 7–8 % take 14–28 ms, so the frame misses one to two display refreshes. Because dt follows the real frame time, a shark moves two or three frames' worth of distance in that frame. A large, smooth, steadily moving shape like a shark shows that as a visible jump. Thousands of small, wiggling fish hide it.

Measured on 2026-11-29 (Apple M1 Pro, 120 Hz, `N_FISH = 4000`, `N_SHARKS = 2`, Release build), about 530 frames per run after a 20-frame warm-up:

| Build | 8–10 ms | 10–12 ms | 14–18 ms | 22–28 ms |
|---|---|---|---|---|
| Commit 761d9d0 | 499 | 3 | 20 | 15 |
| Working tree with shark lighting and eye bumps | 487 | 1 | 23 | 20 |

A typical stretch of frame times, in ms: `8.5 8.5 8.5 8.4 14.4 8.5 9.1 15.7 8.5 8.5 8.5`. The slow frames come singly or in pairs, a few tenths of a second apart, with no fixed period.

**Ruled out.**
- **The shark body animation.** Logging every spine node and every left outline point of one shark per frame showed each one moving an even step every frame. The frame-to-frame velocity deviation is below 0.01 m/s, with no stalls. The nose speed tracks `kin.v` (about 1.0 m/s) every frame. The body is rebuilt from the nose path every frame. Nothing in it updates at a lower rate.
- **The shark drawing.** A 4 s CPU profile (`sample`) puts `drawShark` at 8 of about 3,000 main-thread samples (about 0.3 %).
- **The shark lighting and eye-bump changes.** Commit 761d9d0, from before them, stutters the same way.

**Where the time goes** (same profile, main thread): `DrawTriangleStrip` drawing the fish, about 1,600 samples, mostly in raylib's `rlVertex3f`, plus `EndDrawing` at about 730. On the OpenMP worker threads, `desiredFishAcceleration` dominates the CPU work.

**Cause: the vsync swap in `EndDrawing`.** Measured on 2026-11-30 by timing each stage per frame. Simulation (about 1 ms) and building the draw batch (about 5.2 ms) take the same time in fast and slow frames. All of the extra time is in `EndDrawing`: about 2 ms normally, 10–18 ms in slow frames. It happens only with vsync on. About 6.5 ms of the 8.3 ms budget goes before the swap, so a small delay misses a refresh. raylib's `SetTargetFPS` wait on top of vsync makes some frames miss two refreshes.

| Config (700 frames each) | < 10 ms | 12–18 ms | 18–30 ms |
|---|---|---|---|
| vsync + `SetTargetFPS(120)` | 652 | 27 | 21 |
| vsync, `SetTargetFPS(0)` | 614 | 85 | 0 |
| No vsync, `SetTargetFPS(120)` | 699 | 0 | 0 |
| Neither | 700 | 0 | 0 |

Not measured: GPU time, so why the swap misses is a guess.

**Fix.** `FLAG_VSYNC_HINT` removed; `SetTargetFPS` paces the frames. Possible side effect: frames average 8.46 ms against an 8.33 ms refresh, so one frame may repeat about every 0.5 s. Not seen when checked by eye.

**How to reproduce the measurement.** In a copy of `fishes.cpp`, print `dt` once per frame just before the `std::swap` calls at the end of the main loop. Run for 6 s and bucket the values. Do not measure in the project build. Printing every frame adds a little time per frame.
