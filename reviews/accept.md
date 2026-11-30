## Round 1

**Verdict:** pass

### Requirements
| Requirement | Result | Evidence |
|---|---|---|
| R1 | met | `tests/screen_layout_tests.cpp` (default scale below the cap, rounding); `tests/screen_and_settings_system_tests.cpp` (counts from parsed settings text) |
| R2 | met | `tests/screen_layout_tests.cpp` (cap's area fills the world at a smaller scale); `tests/screen_and_settings_system_tests.cpp` (cap from settings text, out-of-range cap reaches the layout at its maximum) |
| R3 | met | `tests/screen_layout_tests.cpp` (aspect sweep, below and above the cap) |
| R4 | met | `tests/screen_layout_tests.cpp` (sweep of 400 screen areas; continuity at ±0.1 % of the cap point) |
| R5 | met | `tests/screen_layout_tests.cpp` (exact, +1 and below-ratio cases); `tests/screen_and_settings_system_tests.cpp` (shark ratio from settings text) |
| R6 | met | `tests/screen_layout_tests.cpp` (`worldForWindow`); `tests/screen_and_settings_system_tests.cpp` (shrunk window keeps the startup scale and counts); `src/main.cpp` keeps `layout.scale` and never respawns on resize |
| R7 | met | `tests/keep_inside_tests.cpp` (all sides and corners, inside the clearance); `tests/screen_and_settings_system_tests.cpp` (after a window shrink) |
| R8 | met | `tests/keep_inside_tests.cpp` (inside fish and shark unchanged) |
| R9 | met | `tests/keep_inside_tests.cpp` (heading, speed, yaw rate) |
| R10 | met | `tests/keep_inside_tests.cpp` (path, spine and body line offset by the nose offset; motion, hunger, target unchanged) |
| R11 | met | `src/user_settings.h` `Setting` enum and `src/config.h` `USER_SETTINGS`: the 12 settings, keys and ranges match the spec |
| R12 | met | `tests/user_settings_tests.cpp` (comments with meaning, unit and range; round trip of the test table and of the config's table) |
| R13 | met | `tests/user_settings_tests.cpp` (blank, comment, whitespace, missing, unknown, unparsable, non-integer fish cap, out of range, repeated) |
| R14 | met | `tests/user_settings_tests.cpp` (byte-wise comparison of the parameter set); `tests/screen_and_settings_system_tests.cpp` (shark sight range from text changes the target hunting picks, steering gets the same value) |
| R15 | met | `tests/user_settings_tests.cpp` (top, order, old lines removed anywhere, other lines unchanged, idempotent) |
| R16 | met | Confirmed by the user in the running app: deleting the file and starting rewrote it with the defaults; edits take effect at the next start |
| R17 | met | Confirmed by the user: `separation = lots` showed the overlay at startup and wrote one `# warning:` line to the file |
| R18 | met | Confirmed by the user: native fullscreen in its own Space on the main monitor at full density; other windows keep their size |
| R19 | met | Confirmed by the user: Dock at the bottom edge, menu bar and title bar with close button at the top edge |
| R20 | met | Confirmed by the user: close button, Cmd+Q and Esc each quit |
| R21 | met | Confirmed by the user: cursor hides when still and shows on movement |
| R22 | met | Confirmed by the user: after leaving fullscreen and resizing, the seabed fills the window and all fish and sharks stay inside |
| R23 | met | `build/frame_probe`, Release, M1 Pro built-in display (confirmed by the user), 9000 fish and 3 sharks: 14.21, 15.55, 14.07 ms; mean 14.6 ms ≤ 16.7 ms |

### Unnecessary comments
- None. Every comment added in this cycle gives a unit or a frame.

### Tests added
- `tests/screen_and_settings_system_tests.cpp` (added to `shark_body_tests` in `CMakeLists.txt`):
  - the fish density, fish cap and shark ratio in a settings text set the counts and world the layout gives, below and above the cap;
  - a fish cap above its range in the settings text caps the layout's fish count at the range's maximum;
  - the shark sight range in the settings text decides which fish a shark targets, and steering gets the same value;
  - after the window shrinks, the world is the window at the startup scale, keep inside holds every fish and shark, and the counts stay the same.

### Earlier findings
- None. This is the first round.
