# 01: Saver tracer bullet: Fishes runs as a screensaver
Depends on: none
Covers: R2 (without the probe printout), R3, R7, R16

## What to build
The thinnest path from source to a running saver in the real saver host. See the spec's design decisions on the native view, the raylib backend, the second raylib build, the macOS-only target, one raylib instance per process, the main display only and stopping. `spike/` (excluded from git) is a working reference: `spike/FishesSpikeView.mm`, `spike/raylib/platforms/rcore_saver.c` and `spike/CMakeLists.txt`.

- **Early checks, first.** Use the spike saver or a minimal build in the saver host, and write the results in the handoff. If either check fails, stop and ask, because the approach changes.
  - Does the home folder from the user account database give the user's real home inside the saver host, not the container?
  - What does Gatekeeper do with a quarantined `.saver`? Copy the built saver, add a `com.apple.quarantine` attribute as a browser download would, install it, and record exactly what macOS shows and what approves it.
- **Distribution build:**
  - Add a second raylib build per architecture from the same pinned source, with the saver platform backend added by a patch step. The app's raylib build stays untouched.
  - Pass its install prefix to the Fishes project through a cache variable.
- **Fishes project:** when that variable is set on Apple, build the saver view as a static library, and the `.saver` bundle module from it. Without the variable, the development build is unchanged (R16).
- **Saver view:**
  - hosts an `NSOpenGLView` (3.2 Core, high-resolution backing, swap interval 0)
  - on the main display, lays out with `screenLayout` of the main display's size in points, using the config defaults (the settings come in issue 02), and runs `stepFrame`
  - on other displays, draws black
  - one raylib owner per process
  - stops on `com.apple.screensaver.willstop` and on `stopAnimation`, releasing GL and the simulation
  - frame pacing is issue 03; until then use the host timer as the spike did
- **Packaging:** in the distribution build, a universal, ad-hoc signed `build-dist/Fishes.saver` with the `Info.plist` values of R13. The zip and the check come in issue 02.
- Amend the rule in the project `CLAUDE.md` that macOS-only code lives in `native_fullscreen`, so it also names the saver target.

## Interfaces
- A cache variable naming the saver raylib's install prefix. It is absent in the development build.
- The view class `FishesSaverView`, the bundle's `NSPrincipalClass`.
- The view code as its own static library, so `saver_probe` (issue 03) can link it.

## Acceptance criteria
- [ ] The handoff records both early checks and their results.
- [ ] A fresh development build configures, builds and passes the existing tests, with no saver target and no saver raylib (R16).
- [ ] The distribution build makes `Fishes.saver`, holding arm64 and x86_64, with a valid ad-hoc signature.
- [ ] Installed in `~/Library/Screen Savers`, the saver shows fish on the main display via the Preview button and as the real screensaver.
- [ ] After dismissal, each saver host process uses below 1 % CPU on average over 10 s, measured within 5 s. Activating the saver again starts a fresh simulation (R7).
- [ ] The code makes other displays draw black and run no simulation (R3). This can't be tested on one display; the handoff says so.
