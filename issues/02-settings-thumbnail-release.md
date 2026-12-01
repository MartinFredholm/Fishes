# 02: Settings, preview thumbnail, and the saver in the release
Depends on: 01
Covers: R1, R8, R9, R10, R11, R12, R13, R14, R15

## What to build
Three independent parts on top of the saver from issue 01. See the spec's design decisions on settings, the preview thumbnail and the release.

**Settings (R8–R11).**
- Prefactor first: the settings reading takes the home folder as an argument, and the app passes `$HOME`. The app's behaviour stays the same: it writes the defaults when the file is missing, and writes the warnings into the file.
- Add a read-only variant that never creates or changes a file or folder.
- The saver finds the real home through the user account database, reads read-only, and applies the values to its layout and parameters as `main` does.
- The full-screen view shows the warnings in the overlay for `WARNING_DISPLAY_TIME`. The overlay's heading doesn't say they were written to the file. The thumbnail shows no overlay.

**Preview thumbnail (R1).**
- A raylib-free function that turns the main display's size and the thumbnail's size into the thumbnail layout: the main display's counts and world area, in the thumbnail's aspect ratio.
- The saver uses it for the preview view, with the settings applied.

**Release (R12–R15).**
- The distribution build's zip holds `Fishes.app` and `Fishes.saver` at its top level.
- `distribution/check.sh` gets pass or FAIL lines for the saver executable's:
  - architectures
  - per-slice minimum macOS
  - linked libraries
  - `Info.plist` values
  - exact bundle files
  - ad-hoc signature
- It also gets lines for the zip's top level and for both bundles' signatures after unzipping.
- The existing compile-command CPU-flag checks must cover the saver sources too.
- The expected values are written in the script, as for the app.

## Interfaces
- `ParsedSettings readUserSettings(const SettingsTable &table, const std::filesystem::path &home)`: the app's behaviour.
- `ParsedSettings readUserSettingsReadOnly(const SettingsTable &table, const std::filesystem::path &home)`.
- `ScreenLayout thumbnailLayout(float main_width, float main_height, float thumbnail_width, float thumbnail_height, const LayoutParams &params)`. Sizes are in points.

## Acceptance criteria
- [ ] Unit tests for R1 over several sizes, with the thumbnail both wider and narrower than the main display. Expectations are derived from `screenLayout` with test-built layout parameters:
  - the counts are equal
  - the world area is equal within a relative 1e-4
  - the aspect ratio is equal within a relative 1e-4
  - the scale equals the world width divided by the thumbnail width
- [ ] Unit tests on a temporary home folder, with a test-built settings table:
  - the path is under the given home
  - read-only with a missing file returns the defaults and leaves the folder empty
  - read-only with bad values returns the warnings, and the file's bytes and modification time are unchanged
  - the app's reading still writes the defaults and the warnings (R11)
- [ ] All existing tests pass.
- [ ] In the saver host, changing `fish_cap` in the app's settings file changes the saver. A bad value shows the overlay in full screen and leaves the file unchanged (R8–R10).
- [ ] The preview thumbnail shows a miniature of the main display, by eye.
- [ ] `distribution_check` passes with the new lines. Breaking one expected value in a scratch copy of the script makes the matching line FAIL.
