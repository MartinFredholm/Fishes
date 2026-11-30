# 01: Native fullscreen with screen layout
Depends on: none
Covers: R1, R2, R3, R4, R5, R18, R19, R20, R21

## What to build
This is the tracer bullet. A double-click opens Fishes in macOS native fullscreen on the main monitor. The world and the fish and shark counts follow from the monitor through the screen layout. See the spec's design decisions for native fullscreen, spawning after fullscreen, and the fish cap.

Prefactoring comes first and keeps the build green:
- The view, the world and the fish and shark counts become run-time values in the program, not config constants. The config keeps the starting values: default scale, fish density, fish cap and shark ratio.
- Spawning takes the world as a parameter.
- One frame's work (simulate, then draw) moves out of `main` into a function that both the app and the frame probe (issue 05) can call.
- The config's parameter structs are gathered into one run-time parameter set, built from the config defaults. Issue 03 overrides it from user settings.

Then:
- Add the raylib-free screen layout.
- Open the window on the main monitor and request native fullscreen through the window's Cocoa handle, with the macOS-only code behind a build condition.
- Compute the layout from the main monitor's size in points.
- Draw black until the window reaches fullscreen size, or until the fullscreen timeout passes, then spawn and run.
- Keep the close button, Cmd+Q and Esc quitting the app.
- Hide the cursor after it hasn't moved for the cursor hide delay, and show it again when it moves.
- Put every new tuning value in the config.

## Interfaces
- **Screen layout:** `LayoutParams {default_scale [m/pt], fish_density [fish/m²], fish_cap, shark_ratio}`. A function from the screen size in points plus `LayoutParams` to `{scale [m/pt], World, fish_count, shark_count}`. A function giving the world for a window size in points at a given scale (R6, used by 02). Raylib-free.
- **Parameter set:** one struct holding the parameter structs the frame step uses: fish and shark steering, motion, safety, hunting, body, and the drawing params. It is built from the config defaults. Issue 03 changes its fields.
- **Frame step:** a function that advances and draws one frame from the simulation state (fish, sharks, blood clouds, grid), the parameter set, the world, the view, the seabed and dt. The app and the frame probe both call it.

## Acceptance criteria
- [ ] Unit tests for the screen layout cover R1–R5, with their own `LayoutParams`, and derive every expectation from those values: below the cap, above the cap, aspect ratio, a monotonic sweep with continuity at the cap point, and shark rounding.
- [ ] The build passes and all existing tests pass.
- [ ] `fishes` opens in native fullscreen on the main monitor without changing the display mode, and terminals keep their size (R18, checked by eye).
- [ ] The Dock shows at the bottom edge, and the menu bar and title bar with the close button show at the top edge (R19, checked by eye).
- [ ] The close button, Cmd+Q and Esc each quit (R20, checked by eye).
- [ ] The cursor hides when it's still and shows when it moves (R21, checked by eye).
- [ ] On the 1512 × 982-point built-in display, the fish and shark counts printed at startup match R1 and R5 for the config values.
