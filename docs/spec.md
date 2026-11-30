# macOS fullscreen in standalone mode

## Problem
Fishes runs in a fixed 1500 × 800-point window with a fixed world, 4000 fish and 2 sharks. It doesn't fill the screen. Raylib's borderless windowed mode changed the macOS display mode, so it can't be used. Friends will also want to change the number of fish and sharks and the boids behaviour without rebuilding.

## Goal
In standalone mode on macOS, a double-click opens Fishes in native fullscreen on the main monitor, at the screen's size and pixel density. The fish and shark counts follow the screen area up to a fish cap, above which the scale shrinks. A small set of user settings is read from a text file, and bad values never stop the program from starting.

## Requirements

Screen layout
- **R1**: Below the fish cap, the scale is the default scale, the world is the screen size in points times the scale, and the fish count is the world area times the fish density, rounded to the nearest integer.
- **R2**: When the world area at the default scale times the fish density exceeds the fish cap, the fish count is the fish cap. The world area is the fish cap divided by the fish density, within 0.1 %. The scale is below the default scale.
- **R3**: The world's aspect ratio equals the screen's within 0.1 %, below and above the fish cap.
- **R4**: As the screen area grows with a fixed aspect ratio, the fish count never decreases and the scale never increases. The scale is continuous where the fish cap is reached: at screen areas 0.1 % on either side of that point, the scales differ by less than 0.1 %.
- **R5**: The shark count is the fish count divided by the shark ratio, rounded up.
- **R6**: For a given window size and scale, the world is the window size times the scale. On a resize the scale and the fish and shark counts don't change.

Keep inside
- **R7**: After keep inside, each fish's position and each shark's nose lie inside the world, inset by that entity's wall clearance.
- **R8**: A fish or shark that was already inside is unchanged.
- **R9**: A fish that was moved keeps its heading, speed and yaw rate.
- **R10**: A shark that was moved is translated as a whole: its nose path and spine move by the same offset as its nose, and its heading, speed, yaw rate, hunger and target are unchanged.

User settings
- **R11**: The user settings are fish density, fish cap, shark ratio, fish separation, fish cohesion, fish alignment time, fish sight range, fish comfort range, fish flee strength, fish flee range, shark chase strength and shark sight range. Each has a default, a minimum and a maximum.
- **R12**: The defaults text contains every user setting at its default, each with a comment giving its meaning, unit and range. Parsing the defaults text gives the defaults and no warnings.
- **R13**: Parsing follows these rules:
  - Blank lines and lines starting with `#` are ignored, and whitespace around keys and values is ignored.
  - A missing key takes its default, with no warning.
  - An unknown key gives a warning.
  - A value that doesn't parse takes its default and gives a warning. The fish cap must be an integer.
  - A value outside its range takes the nearest bound and gives a warning.
  - A repeated key uses the last value and gives a warning.
- **R14**: Applying user settings to the config's parameter structs changes only the values the settings name. The shark sight range sets both the hunting and the steering sight range.
- **R15**: Writing warnings into the settings text puts them as `# warning:` lines at the top. It removes the previous `# warning:` lines and keeps every other line unchanged and in order. Doing it twice with the same warnings gives the same text as doing it once.
- **R16**: At startup the program reads the settings file once. If the file is missing, it writes the defaults text. If the file can't be read or written, the program runs on the defaults. Changes take effect at the next start.
- **R17**: When parsing gave warnings, they are shown on screen at startup for a few seconds and written into the settings file (R15).

Window and fullscreen (checked by eye in the running app)
- **R18**: The app opens in macOS native fullscreen on the main monitor, in its own Space, at the full pixel density. The display mode doesn't change: other windows, such as terminals, keep their size.
- **R19**: In fullscreen, the cursor at the bottom edge shows the Dock, and the cursor at the top edge shows the menu bar and the title bar with the close button.
- **R20**: The close button, Cmd+Q and Esc each quit the app.
- **R21**: The cursor hides after it hasn't moved for a few seconds and shows again when it moves.
- **R22**: After leaving fullscreen and resizing the window, the seabed fills the window, and every fish and shark stays inside the world.

Performance
- **R23**: With the fish cap reached at its default value of 9000, the mean frame time on the development Mac (M1 Pro, built-in display) is at most 16.7 ms, measured with the frame probe.

## Design decisions
- **Native fullscreen through the window's Cocoa handle, behind a macOS-only build condition.** Reason: raylib has no call for native fullscreen, and its fullscreen and borderless calls change the display mode or leave the menu bar showing. Rejected: `ToggleBorderlessWindowed`, which changed the display mode in a test on 2026-11-30.
- **Counts and scale come from the main monitor's size in points at startup.** Reason: the main monitor is predictable, and its size is known before the fullscreen animation ends.
- **The simulation spawns only once the window has reached fullscreen size, or after a timeout; until then it draws black.** Reason: the world follows the window, so spawning during the animation would first squeeze the fish into the smaller window.
- **The fish count is the fish density times the area, up to the fish cap. Above the cap, the scale shrinks.** Reason: the shoals look the same on every screen, and the frame rate stays bounded. Rejected: a fixed count, which gives sparse shoals on big screens; no cap, about 41 fps on an ultrawide screen.
- **The shark count is the fish count divided by the shark ratio, rounded up.** Reason: there's never less than one shark per shark-ratio fish.
- **On resize the scale stays, and the world follows the window.** Reason: fish keep their size on screen. Rejected: a fixed world area, where fish change size as the window changes.
- **Keep inside translates a shark as a whole.** Reason: moving only the nose would tear the body away from the nose path.
- **The window has a minimum size.** Reason: a tiny window would give a world smaller than a shark and the wall buffers.
- **User settings are a plain `key = value` file with `#` comments in `~/Library/Application Support/Fishes/`, written with the defaults when it's missing.** Reason: it's easy to edit by hand and needs no library, the location survives app updates, and friends see every setting. Rejected: JSON, which can't hold comments and needs a parser; TOML, which needs a new library; next to the app, where it's often read-only and the `.saver` won't see it.
- **Bad values fall back to the default or the nearest bound, and the program keeps running.** Reason: a screensaver must never fail to start.
- **Warnings appear both on screen and in the file.** Reason: the friend editing the file sees them at once, and still sees them the next time the file is opened.
- **All user settings apply at the next start.** Reason: count changes need a respawn anyway, and live reloading is deferred.
- **The settings module is raylib-free and works on text, not files.** Reason: parsing, bounds and warnings can be tested without a file system.
- **The frame probe is a build target in the repo.** Reason: R23 must be repeatable, and later cycles (the release and faster drawing) reuse it.

Starting values (tuning, in the config):
- Default scale 0.02 m/pt.
- Fish density 8.5 fish/m², fish cap 9000, shark ratio 3000.
- Cursor hide delay 2 s, warning display time 5 s, fullscreen timeout 2 s.
- Minimum window 600 × 400 pt.
- User settings ranges:

| User setting | Range |
|---|---|
| Fish density | 1–30 fish/m² |
| Fish cap | 100–20,000 |
| Shark ratio | 500–20,000 |
| Separation | 0–10 m/s² |
| Cohesion | 0–10 1/s² |
| Alignment time | 0.05–5 s |
| Fish sight range | 0.1–3 m |
| Comfort range | 0.05–2 m |
| Flee strength | 0–10 m/s² |
| Flee range | 0–10 m |
| Chase strength | 0–10 m/s² |
| Shark sight range | 1–20 m |

Settings file keys: `fish_density`, `fish_cap`, `shark_ratio`, `separation`, `cohesion`, `alignment_time`, `fish_sight_range`, `comfort_range`, `flee_strength`, `flee_range`, `chase_strength`, `shark_sight_range`.

## Testing approach
- Seams:
  - **Screen layout:** screen size and layout values in, scale, world and counts out. It catches R1–R6 and misses the monitor query and fullscreen.
  - **Keep inside:** world, fish and sharks in, fish and sharks moved inside. It catches R7–R10 and misses the seabed and grid rebuild in the main loop.
  - **User settings text:** parse, defaults text, apply, and write warnings. It catches R11–R15 and misses file paths and disk access.
- R1–R6: unit tests with their own layout values. The expectations are derived from those values: the area, the cap point and the aspect ratio. R4 checks a sweep of screen sizes.
- R7–R10: unit tests with their own worlds, fish and sharks placed outside on each side and at the corners. They also check that a shark's spine is the same before and after, up to the offset.
- R11–R15: unit tests on text built in the test. Bounds and defaults come from a settings table built in the test, not from the config. One test checks the round trip of the config's defaults text, as a guard that the config's table is consistent.
- R16, R17: checked in the running app. Delete the file and start, then start with a file containing a bad value. Check by eye that the overlay appears and the file gets a `# warning:` line.
- R18–R22: you check them by eye in the running app.
- R23: the frame probe is a build target that runs the main loop with the fish cap reached and prints the mean frame time. Release build, 700 frames after a 20-frame warm-up, the mean of 3 runs.

## Out of scope
- Live reloading of user settings.
- A settings UI.
- The release, packaging and code signing.
- The `.saver` and screensaver mode.
- Windows and Linux, beyond keeping macOS-only code behind a build condition.
- Faster fish drawing.
- Changing the fish or shark counts on resize.
