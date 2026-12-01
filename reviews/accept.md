## Round 1

**Verdict:** pass

### Requirements
| Requirement | Result | Evidence |
|---|---|---|
| R1 | met | `tests/screen_layout_tests.cpp` "the thumbnail layout is the main display's layout in the thumbnail's aspect ratio" (several M and T, T wider and narrower). Saver probe, thumbnail: counts and scale equal `thumbnailLayout`'s. |
| R2 | met | Saver probe, 3 runs: full screen 1512 × 982 pt, 9000 fish, 3 sharks, 0.026704 m/pt, equal to `screenLayout`'s: pass. `saver_view_macos.mm` lays out from the main display's frame size with `applyToLayout` of the user settings, as `main.cpp` does. |
| R3 | met (by reading, unverified) | One display on this Mac. `showsFishes` is false off the main display, so the view never becomes `newest_started`, never acquires raylib, and `drawRect:` fills black. |
| R4 | met | Saver probe, 3 runs: render 3024 × 1964 px = backing (full screen), 286 × 160 px = backing (thumbnail): pass. |
| R5 | met | Saver probe, fish cap reached, 700 frames after warm-up: 11.83, 11.81, 11.63 ms, all below 16.7 ms. |
| R6 | met | Saver probe at 120 Hz: full screen 84.6–86.0 fps (≤ 1.05 ×); thumbnail 116.3–119.8 fps (≤ 1.05 × and ≥ 0.90 ×). Pacing logic tested in `tests/frame_pacer_tests.cpp`. |
| R7 | met | Code: `willstop` observer and `stopAnimation` both call `releaseRaylib` (seabed, `CloseWindow`, simulation, GL view). The next `animateOneFrame` spawns a fresh simulation. Manual CPU and restart check: confirmed by the user ("I have tested all the stuff i need to test personally"). |
| R8 | met | Code: real home from `getpwuid(getuid())`, passed to `readUserSettingsReadOnly`; settings feed `applyToParameters` and `applyToLayout` for both thumbnail and full screen. `tests/settings_file_tests.cpp` (path under the given home). New system test: the saver's reading of the app's file gives the app's values, warnings and layouts. Manual `fish_cap` check: confirmed by the user. |
| R9 | met | `tests/settings_file_tests.cpp`: missing file leaves the home empty; bad values return the warnings with bytes and modification time unchanged. |
| R10 | met | Code: overlay lines only when not preview, cleared after `WARNING_DISPLAY_TIME` from start; heading "Settings warnings:" makes no claim about the file. By eye: confirmed by the user. |
| R11 | met | `main.cpp` passes `$HOME` to `readUserSettings`, heading unchanged. `tests/settings_file_tests.cpp`: the app's reading writes the defaults and the warnings in a temporary home. All existing tests pass. |
| R12 | met | `distribution_check`: saver arm64 + x86_64, minimum 11.0, system libraries only, each architecture's CPU baseline, no native CPU flag: pass. |
| R13 | met | `distribution_check`: all saver `Info.plist` keys pass, expected values written in `check.sh`. |
| R14 | met | `distribution_check`: saver bundle holds only the expected files; valid ad-hoc signature. |
| R15 | met | `distribution_check`: zip holds `Fishes.app Fishes.saver`; both unzipped bundles have valid ad-hoc signatures. |
| R16 | met | Fresh configure and build of the development build in a scratch folder: no saver target, no `raylib_saver`, 212 tests pass. |
| R17 | met | Manual: confirmed by the user. |
| R18 | met | README: "Use it as your screensaver" and "Remove the screensaver". `docs/releasing.md`: saver probe (R4–R6), thumbnail and full-screen look, CPU check after dismissal, settings check. |

### Unnecessary comments
None. `distribution/saver_raylib/rcore_saver.c` keeps the upstream raylib template comments, including its `TODO`s. Not counted, because the file is a derived copy of a third-party file and the header says so.

### Tests added
- `tests/screen_and_settings_system_tests.cpp` "system: the saver reads the file the app wrote its warnings into and gets the app's values, warnings and layouts": the app's reading writes warnings into a bad-values file; the saver's read-only reading of that file gives the same values and warnings, the same full-screen layout, and a thumbnail with the same counts.
- `tests/screen_and_settings_system_tests.cpp` "system: the saver reads the defaults file the app wrote and gets the defaults, without warnings".

### Earlier findings
None (first round).
