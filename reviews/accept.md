## Round 1

**Verdict:** pass

### Requirements
| Requirement | Result | Evidence |
|---|---|---|
| R1 | met | `distribution_check` passes. A scratch copy thinned to arm64 fails R1 and exits 1. |
| R2 | met | `distribution_check` passes. `vtool -show-build`: minos 11.0 for both slices. `otool -l`: all 27 raylib and 34 libomp objects declare minos 11.0 for both architectures. |
| R3 | met | `distribution_check` passes (`otool -L`/`-l` on both slices). |
| R4 | met | `distribution_check` passes. No `-mcpu`/`-march` flag in any `flags.make` of the raylib and libomp builds. A scratch `compile_commands.json` with `-mcpu=native` fails both R4 checks. |
| R5 | met | `cmake --build build-dist --target distribution_tests`: 199/199 test cases on arm64 and on x86_64 under Rosetta. |
| R6 | met | `build-dist/arm64/frame_probe`, 3 runs, 9000 fish (cap reached): 13.97, 13.68 and 14.13 ms. Assumed to be on the built-in display. |
| R7 | met | `cmake --build build` and `./build/shark_body_tests`: 199/199. `build/compile_commands.json` still has `-mcpu=native`. `build/fishes` links Homebrew raylib and libomp. |
| R8 | met | `distribution_check`: all nine plist checks pass. A scratch copy with a changed `CFBundleVersion` fails. |
| R9 | met | `distribution_check` passes. A scratch copy with an extra file in `Resources` fails R9. |
| R10 | met | `distribution_check` passes (`codesign --verify --deep --strict`, `Signature=adhoc`). |
| R11 | met | Both slices launched from `build-dist/Fishes.app`. The user checked fullscreen, sharpness, settings file and icon by eye: "it looks good to me". |
| R12 | met | `distribution_check`: `Fishes-0.1.0.zip` holds only `Fishes.app`, and the unzipped app verifies. |
| R13 | met | `distribution_check` passes. With a scratch clone whose HEAD is tagged `v0.2.0`, the tag check fails and the script exits 1. Tagged `v0.1.0`, it passes. |
| R14 | met | `distribution/check.sh` via the `distribution_check` target prints pass/FAIL per check and exits 1 on any failure (see the mutations above). |
| R15 | met | `tests/icon_tests.cpp` "every segment is L / (n - 1) long" |
| R16 | met | `tests/icon_tests.cpp` "node i and node n - 1 - i reflect through the midpoint" |
| R17 | met | `tests/icon_tests.cpp` "at depth zero the spine is a straight line of length L" |
| R18 | met | `tests/icon_tests.cpp` "icon placement" suite, plus rotated spines in "icon review" |
| R19 | met | `build/icon_tool` into the scratchpad: ten PNGs at the named pixel sizes. Its `.icns` is byte-identical to `resources/Fishes.icns` and to the bundle's. The distribution build does not reference `icon_tool`. |
| R20 | met | Judged by the user: "it looks good to me". |
| R21 | met | README read: covers what Fishes is, the screenshot (`docs/screenshot.jpg`, 1500 px wide), install steps, Open Anyway and the `xattr` fallback, the settings file location, all 12 `USER_SETTINGS` keys, and lowering `fish_cap` on Intel. |
| R22 | met | `docs/releasing.md` gives the steps in the order R22 requires. |

### Unnecessary comments
None.

### Tests added
None. The icon tests already test R15–R18 at system level through `buildBodyShape`. The distribution requirements are checked by the distribution check, which was exercised with mutated scratch copies.
