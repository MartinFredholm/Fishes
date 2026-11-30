# macOS release

## Problem
Fishes only runs on the machine that built it. The binary links raylib and libomp from Homebrew, is compiled with `-mcpu=native`, and targets the build machine's macOS (15). A friend without Homebrew, on another Mac, cannot run it, and there is nothing to download.

## Goal
A friend on any Mac with macOS 11 or later, Apple Silicon or Intel, downloads a `.zip` from the GitHub repository's Releases page, moves `Fishes.app` to Applications, approves it once through Gatekeeper as the README describes, and it runs in standalone mode without installing anything else.

## Requirements

### Distribution build
- **R1**: The distribution build produces `Fishes.app` whose executable contains exactly two architectures, arm64 and x86_64.
- **R2**: Both slices of the executable declare a minimum macOS of 11.0. Every object in the static raylib and libomp archives that the distribution build links declares a minimum macOS of at most 11.0.
- **R3**: The executable links only libraries and frameworks under `/usr/lib` and `/System/Library`. No path under `/opt/homebrew` or `/usr/local` appears.
- **R4**: No compile command of the distribution build contains `-mcpu=native` or `-march=native`. arm64 compiles with `-mcpu=apple-m1`; x86_64 compiles with `-march=ivybridge`.
- **R5**: The existing test suite, built by the distribution build, passes for each architecture: arm64 natively and x86_64 under Rosetta.
- **R6**: On the M1 Pro built-in display, the arm64 `frame_probe` from the distribution build reports a mean frame time below 16.7 ms with the fish cap reached, in each of three runs.
- **R7**: The development build is unchanged: same dependencies (Homebrew), same flags, same targets, same commands from the project `CLAUDE.md`.

### App bundle
- **R8**: `Info.plist` holds: name and display name `Fishes`, bundle identifier `io.github.martinfredholm.fishes`, short version and build version equal to the CMake project version, executable name, icon file, minimum system version 11.0, and high-resolution capable set to true.
- **R9**: The bundle contains the executable, `Info.plist` and the icon, and nothing else. `frame_probe`, the tests and the icon tool are not in it.
- **R10**: The bundle has a valid ad-hoc signature: `codesign --verify --deep --strict` succeeds.
- **R11**: The app behaves as the development build in standalone mode. It enters native fullscreen, renders at the display's full pixel density, and reads and writes the user settings at `~/Library/Application Support/Fishes/settings.txt`. Checked by eye at launch, for both architectures on this Mac.

### Release
- **R12**: The download is `Fishes-<version>.zip`, containing `Fishes.app` at its top level. Unzipping it gives an app that passes R10.
- **R13**: The version is the CMake project version, semantic (`X.Y.Z`), starting at `0.1.0`. If `HEAD` carries a tag of the form `vX.Y.Z`, the distribution check fails unless it equals `v` + the CMake project version.

### Distribution check
- **R14**: A build target, the distribution check, verifies R1–R4, R8–R10, R12 and R13 on the built app and `.zip`. It prints each check with pass or fail and exits non-zero if any fails.

### Icon
- **R15**: The icon spine function returns a spine of a given node count n and body length L. Each of its n − 1 segments has length L/(n − 1), within 1e-4 · L.
- **R16**: The icon spine is point-symmetric about its middle: node i and node n − 1 − i are reflections of each other through the midpoint, within 1e-4 · L.
- **R17**: With a curve depth of zero, the icon spine is a straight line of length L.
- **R18**: The whole shark shape built from the icon spine by `buildBodyShape` (outline, rigid parts and dorsal fins) fits inside the icon square, inset by the icon margin on every side. Its bounding box is centred in the square within 1e-3 of the square's side.
- **R19**: The icon tool writes an iconset with the ten macOS icon sizes (16, 32, 128, 256 and 512 pt, each at 1× and 2×) and turns it into an `.icns` with `iconutil`. The `.icns` is committed. The distribution build copies it into the bundle and does not run the icon tool.
- **R20**: How the icon looks (curve depth, margin, background, colours) is not checked. You judge it by eye.

### Documentation
- **R21**: The README is written for friends. It says what Fishes is; shows one still screenshot of the app running, at most 1500 px wide, committed under `docs/`; explains download, unzip and moving to Applications; describes the one-time Gatekeeper approval ("Open Anyway" in System Settings → Privacy & Security) and, as a fallback, the Terminal command that removes the quarantine flag; gives the settings file location and what each user setting does; and says to lower `fish_cap` on a slow Mac, in particular an Intel Mac.
- **R22**: `docs/releasing.md` lists the release steps in order: bump the CMake project version; run the distribution build and the distribution check; run the tests for both architectures; run the arm64 `frame_probe` (R6); launch both architectures by eye (R11); tag `vX.Y.Z`; create the GitHub release by hand with the `.zip` and a short text that links to the README.

## Design decisions
- **Universal (arm64 + x86_64), macOS 11 or later.** Reason: covers almost every Mac a friend still uses; macOS 11 is the first version that runs on Apple Silicon, so both architectures share one floor. Rejected: Apple Silicon and macOS 15 only (Homebrew libraries as they are), which excludes Intel and older macOS.
- **Intel performance is shipped as is.** Reason: no Intel Mac is available to measure on. The README tells friends to lower `fish_cap` instead. Rejected: a per-architecture default fish cap (a guessed value) and runtime adaptation (its own cycle).
- **A separate distribution build; the development build is untouched.** Reason: dev stays fast to build, with native flags. Rejected: one build for both, which makes every dev build slower and drops native flags.
- **Each architecture is built separately; the final executables are joined with `lipo`.** Reason: libomp contains per-architecture assembly, the CPU flags differ per architecture, and the tests then build and run per architecture with no extra setup. Rejected: a single universal pass with per-architecture flags.
- **raylib and libomp are built from source at pinned versions by the distribution build, with a deployment target of 11.0, and linked statically.** raylib stays at 6.2 to match development. libomp comes from a pinned LLVM release. Reason: Homebrew's builds are arm64-only with a minimum of macOS 15, and friends do not have Homebrew. Static linking leaves one self-contained executable. Rejected for libomp: bundling the dylib in `Contents/Frameworks` (another file to sign and a load path that can break), and dropping OpenMP (new code and a new performance check).
- **CPU baselines: `-mcpu=apple-m1` for arm64, `-march=ivybridge` for x86_64.** Reason: the M1 is the oldest Apple Silicon. Ivy Bridge, in the 2013 Mac Pro, is the oldest Intel CPU that macOS 11 supports, and it has no AVX2.
- **Ad-hoc signature only.** Reason: free; friends approve the app once by hand. Rejected: Developer ID and notarization, which cost $99 a year.
- **Built locally and uploaded by hand.** Reason: releases are occasional, and there is no CI to set up. Rejected: GitHub Actions on a tag push.
- **A `.zip`, made with `ditto`.** Reason: Safari unpacks it by itself; it is the simplest to make. `ditto` keeps the bundle's signature and metadata intact. Rejected: a `.dmg`.
- **The version lives in the CMake project; the tag is set by hand and checked.** Reason: one place to bump, and the build does not depend on git state. Rejected: taking the version from the git tag at build time.
- **The icon is the real shark: `buildBodyShape` on an S-shaped spine, drawn by the drawing module's shark drawing, by a separate icon tool run by hand.** Reason: the icon shows the actual shark and its colours, with no second copy of the shape; committing the `.icns` means a later shark change does not alter the icon unnoticed. Rejected: generating it in every distribution build, and drawing it by hand outside the code.
- **The icon spine is its own raylib-free function.** Reason: it is the only new geometry, and it can be tested like the shark body.
- **The release steps live in `docs/releasing.md`, not in the README.** Reason: the README's readers are friends.

## Testing approach
- Seams:
  - **Icon spine** (new): catches wrong segment lengths, a non-symmetric S, and a shark that does not fit the icon square. Misses how the icon looks.
  - **`buildBodyShape`** (existing): reused by the icon, with no second copy of the shape.
  - **Distribution check** (new build target): catches packaging mistakes. Misses runtime behaviour on Intel and on older macOS.
  - **The existing test suite, per architecture**, from the distribution build: catches breakage from the new flags and static libraries. Misses real Intel speed.
- R1–R4, R8–R10, R12, R13: the distribution check (R14).
- R5: the test suite run from the distribution build, arm64 natively and x86_64 with `arch -x86_64`.
- R6: `frame_probe` from the distribution build's arm64 slice, three runs.
- R7: the project `CLAUDE.md` build and test commands still work and the tests pass.
- R11: launched by eye on this Mac, arm64 and x86_64 (under Rosetta).
- R15–R18: unit tests on the icon spine, in the existing test suite. They derive expectations from the node count, length, depth and margin they pass, never from the config.
- R19: run the icon tool and inspect the iconset (ten files, sizes as named) and the `.icns`.
- R20, R21, R22: read and judged by you.

## Out of scope
- Developer ID signing and notarization.
- CI and automated releases.
- A `.dmg`.
- Measuring or tuning speed on Intel; a per-architecture fish cap; runtime adaptation of the fish count.
- More parallel work, including faster fish drawing (stays deferred in the roadmap).
- The known bug where in-range user settings make the world smaller than a shark.
- The `.saver` (cycle 3) and Windows (cycle 4).
- Testing on macOS versions other than the one on this Mac.
