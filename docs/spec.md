# macOS screensaver

## Problem
Fishes only runs in standalone mode. Friends want it as their screensaver, but raylib makes its own window through GLFW, and a macOS screensaver must draw into a `ScreenSaverView` that the saver host creates. A feasibility spike (2026-12-01, macOS 15.7, M1 Pro) showed that raylib can draw into an OpenGL view inside the saver host through a small platform backend of our own. It ran the real frame step at full pixel density, at 9000 fish, with a mean frame time of 11.5 ms.

## Goal
A friend downloads the release zip, installs `Fishes.saver` and picks Fishes in System Settings → Screen Saver. The preview thumbnail shows a live miniature. The saver fills the main display at full pixel density, honours the user settings, stops cleanly when dismissed and then uses no CPU. The standalone app and the development build are unchanged.

## Requirements

Layout
- **R1**: Preview thumbnail layout. Given the main display's size M and the thumbnail's size T, both in points, and the layout parameters, the thumbnail layout has:
  - the same fish and shark counts as `screenLayout` gives for M
  - a world area equal to `screenLayout`'s world area for M, within a relative 1e-4
  - a world aspect ratio (width / height) equal to T's, within a relative 1e-4
  - a scale equal to the world width divided by T's width, consistent with `worldForWindow` for T at that scale
- **R2**: Full-screen layout. On the main display, the saver uses `screenLayout` of the main display's size in points, with the user settings applied, as the app does. The saver probe prints the counts and the scale, and they equal `screenLayout`'s for that size.
- **R3**: Several displays. Only the view on the main display runs the simulation. Views on other displays draw black and run no simulation.

Drawing and timing
- **R4**: Full pixel density. In the preview thumbnail and full screen, raylib's render size equals the view's backing size in pixels. The saver probe checks this and prints pass or FAIL.
- **R5**: Performance. The saver probe at the main display's full-screen size, with the fish cap reached, gives a mean frame time below 16.7 ms. It is measured as in the project's performance check: Release, a 20-frame warm-up, then 700 timed frames.
- **R6**: Frame pacing. The saver aims for the main display's maximum refresh rate. In the saver probe, the frames per second are at most 1.05 × that rate, for both the thumbnail and full screen. The thumbnail runs at no less than 0.9 × that rate.

Stopping
- **R7**: Dismissal. On `com.apple.screensaver.willstop`, or when the host stops the animation, the saver stops drawing and releases its GL resources and the simulation. Within 5 s after dismissal, each saver host process uses below 1 % CPU on average over 10 s. Activating the saver again starts a fresh simulation.

User settings
- **R8**: Settings path. The saver reads the same settings file as the app: `Library/Application Support/Fishes/settings.txt` under the user's real home folder. The real home comes from the user account database, not from `$HOME`, which in the saver host is its container. The settings apply to the preview thumbnail and to full screen, exactly as in the app.
- **R9**: Read-only.
  - If the file is missing, the saver uses the defaults and creates no file and no folder.
  - If the file has bad values, the saver returns the parsed values and the warnings, and the file's contents and modification time stay unchanged.
- **R10**: Warnings. Settings warnings appear in the full-screen overlay for `WARNING_DISPLAY_TIME` after the saver starts. The overlay's heading does not claim the warnings were written to the file. The preview thumbnail shows no overlay.
- **R11**: The app's settings behaviour is unchanged. It reads from `$HOME`, writes the defaults when the file is missing, and writes the warnings into the file.

Bundle and release
- **R12**: The distribution build makes `Fishes.saver`, with an executable that:
  - holds exactly arm64 and x86_64
  - declares minimum macOS 11.0 in each slice
  - links only `/usr/lib` and `/System/Library` libraries, plus static raylib and libomp
  - compiles with each architecture's CPU baseline and no native CPU flag
- **R13**: The saver's `Info.plist` values:

  | Key | Value |
  |---|---|
  | `CFBundleName`, `CFBundleDisplayName` | `Fishes` |
  | `CFBundleIdentifier` | `io.github.martinfredholm.fishes.saver` |
  | `CFBundleShortVersionString`, `CFBundleVersion` | the project version |
  | `CFBundleExecutable` | `Fishes` |
  | `CFBundlePackageType` | `BNDL` |
  | `NSPrincipalClass` | the saver view class |
  | `LSMinimumSystemVersion` | `11.0` |

- **R14**: The saver bundle holds exactly `Contents/Info.plist`, `Contents/MacOS/Fishes` and `Contents/_CodeSignature/CodeResources`, and has a valid ad-hoc signature.
- **R15**: The release zip holds exactly `Fishes.app` and `Fishes.saver` at its top level. Both have a valid ad-hoc signature after unzipping.
- **R16**: The development build configures, builds and tests as before, without the saver and without the saver's raylib build.
- **R17**: Installed from the downloaded, quarantined zip on this Mac, following the README, the saver appears in System Settings → Screen Saver. The thumbnail shows fish, and the Preview button and the real screensaver show the full-screen saver.
- **R18**: Documentation.
  - The README gets a section on installing the saver, and on removing it.
  - `docs/releasing.md` gets the saver steps: the saver probe (R4–R6), installing the built saver and looking at the thumbnail and full screen, the CPU check after dismissal (R7), and the settings check (R8).

## Design decisions
- **A native `ScreenSaverView` hosting an `NSOpenGLView` (OpenGL 3.2 Core, high-resolution backing), with our own raylib platform backend that adopts the view's context.** The frame step and the drawing module stay unchanged.
  - Reason: the spike proved it in the real saver host, and every drawing path stays shared with the app.
  - Rejected: a saver that launches the app as a separate process, because input, the lock screen and the host's lifecycle work against it. Rejected: porting the drawing to Metal, because it duplicates the drawing module.
- **The backend is a raylib platform file derived from raylib's `rcore_template.c`.** It reports the view's size in points and the backing scale, swaps through the current OpenGL context and loads GL functions with `dlsym`.
  - Reason: raylib keeps all window state in one global, and its platform layer is the documented extension point.
- **A second raylib build per architecture, from the same pinned source, with the saver backend added by a patch step.** The app's raylib build is untouched.
  - Reason: the app keeps its GLFW backend, and the saver needs a raylib without GLFW.
- **The saver code is a macOS-only target, built only when the distribution build provides the saver raylib.** The rule in the project `CLAUDE.md` that macOS-only code lives in `native_fullscreen` is amended to name the saver target too.
  - Reason: the development build stays unchanged (R16), and the saver can't run outside the saver host anyway.
- **One raylib instance per process: the most recently started view that shows fish owns it.** A view shows fish if it is the preview thumbnail or on the main display. When a newer one starts, the previous owner releases raylib. Every other view in that process draws black.
  - Reason: raylib's global state allows one context. In the spike the preview thumbnail and full screen ran in separate host processes, so each gets its own instance.
- **The main display only, with the other displays black.**
  - Reason: decided in discussion. One world spanning all displays can't be tested without a second monitor, so it goes on the roadmap's deferred list.
- **The preview thumbnail is a miniature of the main display: the same world area and fish count, in the thumbnail's proportions.**
  - Reason: decided in discussion. The spike's thumbnail, laid out from its own 143 × 80 pt, had a world smaller than one shark. Keeping the area while taking the thumbnail's aspect ratio gives no bars and no cropping, and the drawing needs no view offset.
  - Rejected: the exact world with black bars, or cropped, because both need a view offset in the drawing module.
- **The saver paces its own frames to the main display's maximum refresh rate. The host's animation timer only ticks often (1 ms), and a frame is drawn when its period has passed.** Swap interval 0.
  - Reason: in the spike, the host timer rounded an 11 ms frame up to 16.8 ms at a 1/120 s interval. With a 1 ms timer and no pacing, the thumbnail ran at about 800 fps.
- **The saver stops on `com.apple.screensaver.willstop` as well as on `stopAnimation`, and releases GL and the simulation.**
  - Reason: the saver host stays running after dismissal. The spike showed that `willstop` reliably ends drawing and leaves the host at 0 % CPU.
- **The settings are read read-only, from the real home found through the user account database.**
  - Reason: decided in discussion. The host's `$HOME` is its container, and the sandbox may read any file but writes only inside the container. Writing the defaults or the warnings there would create a second settings file that no one sees.
- **The settings reading takes the home folder as an argument.** The app passes `$HOME`, and the saver passes the real home.
  - Reason: one path rule for both, and tests can use a temporary folder.
- **No overlay in the preview thumbnail.**
  - Reason: at 143 × 80 pt the text can't be read.
- **Universal saver, arm64 and x86_64.**
  - Reason: the saver host has an x86-64 variant for Intel Macs, and the app is universal too.
- **Bundle identifier `io.github.martinfredholm.fishes.saver`, version from the CMake project.**
  - Reason: it is distinct from the app's but recognisably the same program. Like the app's identifier, it is fixed once released.
- **No options sheet in System Settings.**
  - Reason: the settings UI stays deferred on the roadmap.
- **`Fishes.saver` ships in the same zip as `Fishes.app`.**
  - Reason: decided in discussion. One download per release.

## Testing approach
- Seams:
  1. **Screen layout:** `screenLayout` and the new preview thumbnail layout function, both raylib-free.
     - Catches: wrong counts, world and scale.
     - Misses: drawing.
  2. **Settings read-only:** reads the settings for a given table and home folder, run on a temporary folder.
     - Catches: the wrong path, writes, and missing warnings.
     - Misses: whether the real home is found inside the sandbox.
  3. **Saver probe:** a new build target, `saver_probe`, built in the distribution build next to the saver. It's a small app that runs the real saver view in a window at the main display's full-screen size and at the thumbnail size (143 × 80 pt). Like `frame_probe`, it can force the fish cap. It prints the counts, the scale, the render and backing sizes with pass or FAIL, the frames per second and the mean frame time.
     - Catches: performance, pacing and pixel density.
     - Misses: behaviour that only the real saver host shows.
  4. **Distribution check:** extended to cover the saver bundle and the zip.
- How each requirement is verified:

  | Requirement | Verified by |
  |---|---|
  | R1 | Unit tests over several M and T, including T wider and narrower than M. Expectations are derived from `screenLayout` with test-built layout parameters. |
  | R2 | The saver probe's printed counts and scale, compared with `screenLayout` for the printed size. |
  | R3 | Not testable on this Mac (one display). Checked by reading the code, and noted as unverified. |
  | R4, R6 | The saver probe, run as part of the releasing steps. |
  | R5 | The saver probe, three runs, each below 16.7 ms. |
  | R7 | Manual, in the real saver host. Activate the saver, dismiss it, then sample the host processes' CPU with `ps`/`top` for 10 s. Activate it again and check by eye that a fresh simulation starts. Added to the releasing steps. |
  | R8 | A unit test that the path is built under the given home. Manual in the host: change `fish_cap` in the app's settings file and see the change in the saver. |
  | R9 | Unit tests on a temporary folder: a missing file leaves the folder empty; a file with bad values returns warnings, and its bytes and modification time are unchanged. |
  | R10 | By eye: put a bad value in the settings file and activate the saver. |
  | R11 | The existing tests, plus a unit test that the app's reading still writes the defaults and the warnings in a temporary home. |
  | R12–R15 | The distribution check, with new pass or FAIL lines. The expected values are written in the script. |
  | R16 | Configure and build the development build from scratch, and run the existing tests. |
  | R17 | Manual: quarantine a copy (as a browser download does), follow the README, and look. |
  | R18 | Read by the reviewer. R17 exercises the README. |

- Early checks, done first during implementation. If either fails, stop and ask, because the approach changes:
  - the real home, from the user account database, is the user's home inside the saver host
  - how Gatekeeper treats a quarantined `.saver`
- Unit tests build their own layout parameters and settings tables, never the config's.
- `spike/` stays, excluded from git, as a reference until the cycle closes. Then it's deleted.

## Out of scope
- One world spanning all displays, or a world per display (deferred on the roadmap).
- An options sheet in System Settings (settings UI, deferred).
- Live reloading of the settings.
- Notarization and a Developer ID signature.
- A custom thumbnail image for the saver list in System Settings.
- Windows `.scr` (cycle 4).

## Deferred decisions
- **How the README tells friends to approve a downloaded, quarantined saver** (System Settings, an "Open Anyway" button or `xattr`).
  - Resolve after: the early Gatekeeper check with a quarantined copy.
  - Issue: 04 (using the Gatekeeper finding from issue 01)
