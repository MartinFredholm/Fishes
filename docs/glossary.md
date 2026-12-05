# Glossary

## Entities and dynamics

**Fish**: The small schooling prey (boids). `kin.pos` is its body centre. Drawn as a top-down outline with a tail wave, each fish in its own shade of blue.
_Not to be confused with_: shark.

**Shark**: A scalloped hammerhead (*Sphyrna lewini*), the predator. It is the only entity with a body (spine, body wave, outline and rigid parts).
_Not to be confused with_: fish.

**Kinematics**: An entity's dynamic state (`kinematics.h`): position `pos`, heading angle `phi`, speed `v`, yaw rate `r` and the unit vector `heading`. World frame, meters, y down. A positive yaw rate `r` turns screen-left of the swimming direction (`phi` increases). The dynamics are the source of truth. The shark's body reads them and never feeds back.

**Nose**: For a shark, `kin.pos`. It is the point the dynamics integrate and where the spine starts (s = 0). Eating and targeting measure from it. A shark's separation from other sharks measures from its own nose to their body lines. The drawn nose sways around it by the body wave.
_Not to be confused with_: body centre, which is what `kin.pos` means for fish.

**Wall clearance**: `MotionParams::wall_clearance`, in meters. It moves the walls inward for one entity, in the wall repulsion, the flee wall fade and the safety filter. Shark: `SHARK_HALF_SPAN_AT_PECTORAL_TIPS`, so the drawn body stays inside the window. It is applied around `kin.pos`.
_Not to be confused with_: `WALL_BUFFER_DIST`, the distance at which wall repulsion starts.

**Flee**: A fish's steering term away from the sharks' body lines within `FishSteeringParams::flee_range`. Its direction comes from all sharks in range. Its strength is always `FishSteeringParams::w_flee`, whatever the distance.

**Escape turn**: A fish ahead of a close shark breaks sideways instead of fleeing straight away. Each shark's flee direction bends toward the perpendicular of the shark's heading, on the side of the shark's path the fish is on. The bend grows with how far ahead of the shark the fish is and with closeness, from none at the escape range to full at contact. The escape range is set from the shark's turn radius at top speed, so the shark cannot follow the dodge.
_Not to be confused with_: flee wall fade, which acts after the escape turn.

**Flee wall fade**: Near a wall, the part of the flee that points into the wall fades, each axis on its own. It uses the wall repulsion's ramp: no fade at `WALL_BUFFER_DIST` from the wall, fully gone at the wall. The part along the wall stays, and the flee is normalised after the fade, so it keeps its full strength and cornered fish run along the wall instead of into it.
_Not to be confused with_: wall repulsion, which pushes away from the wall and does not depend on the sharks.

**Hunting**: A shark's target selection, hunger and eating. Target selection picks the closest live fish within sight range. Hunger rises once the eat duration has passed since the last meal and scales the chase. Eating kills the target when it is close and in front of the shark, within the eat heading angle, and resets hunger.

**Shark sight range**: The shark has one sight range. `SHARK_STEERING.sight_range` is defined as `SHARK_HUNTING.sight_range`, so target selection and the chase fall-off use the same value.

## Modules

**Simulation module**: `simulation`, the raylib-free logic that moves fish and sharks: spatial grid, steering, control and hunting. It links the shark body module and uses shark avoidance's `OtherShark` type. It does not contain either; they are their own modules.
_Not to be confused with_: drawing module.

**Drawing module**: `drawing`, everything that only affects how things look: fish, shark, blood and seabed drawing, the fish tail phase and blood clouds. It never feeds back into the simulation.
_Not to be confused with_: shark body, which is animation but feeds the body line to steering.

**Config**: `config.h`, the one place for tuning values. It holds every parameter value of the simulation, the drawing and the main loop, plus shark avoidance's horizon, margin and prediction step. It is the developer's file, not something users edit.
_Not to be confused with_: user settings.

**World**: `World` in `world.h`, the world size in meters. World frame, y down, origin at the top-left corner. It is passed as a parameter to the grid, steering, control and shark avoidance. It is a run-time value: the window size times the scale (`worldForWindow`). `main` recomputes it when the window is resized.

**Parameter set**: `ParameterSet` in `parameter_set.h` holds every parameter struct the frame step uses. The config's `DEFAULT_PARAMETERS` builds it, and `applyToParameters` overrides the fields the user settings name.

**Frame step**: `stepFrame` in `frame.h` simulates and then draws one frame. The app and the frame probe both call it, so neither copies the main loop. The caller clamps dt to `MAX_DT`.

**Parameter struct**: One struct per concern (`HuntingParams`, `SafetyParams`, `FishSteeringParams`, `SharkSteeringParams`, the drawing `…Params`), defined in the module that uses it. Its values live in the config. Functions read tuning only through these structs.

**User settings**: The short list of values users may change, chosen from the config: fish density, fish cap, shark ratio, the fish boids values, fish flee and the shark's chase and sight range. They're read from a plain `key = value` file with `#` comments, at `~/Library/Application Support/Fishes/settings.txt` on macOS. If the file is missing, the app writes it with the defaults. The saver reads the same file read-only, from the user's real home (from the account database, `getpwuid`), and never writes it. Values not in the file come from the config. Their table, `USER_SETTINGS`, is in the config. A bad value falls back to its default or the nearest bound, so the program always starts. Warnings appear as `# warning:` lines at the top of the file (app only), and in an overlay for a few seconds at startup. The shark sight range sets both the hunting and the steering sight range.
_Not to be confused with_: config.

**Scale**: Meters per screen point. It is set once at startup: the default scale, 0.02 m/pt, unless the fish cap is reached on a big screen; then it shrinks so the world holds only the fish cap's area, and fish and sharks are drawn bigger. When the window is resized, the scale stays and the world grows or shrinks with the window. A screen point is a pixel at the OS's display scaling, not a physical pixel.

**Screen layout**: `screenLayout` in `screen_layout.h`, raylib-free. It takes the main monitor's size in points and `LayoutParams`, and returns the scale, world and fish and shark counts. It runs once at startup, from the monitor, not the window. On the notched built-in display the fullscreen window is 1512 × 945 pt, but the counts come from 982 pt.

**Thumbnail layout**: `thumbnailLayout` in `screen_layout.h`, raylib-free. It gives the preview thumbnail the main display's fish and shark counts and world area, in the thumbnail's aspect ratio. Scale = √(main world area / thumbnail area), sizes in points.
_Not to be confused with_: screen layout, which the thumbnail layout calls for the main display.

**Keep inside**: `keepInside` in the simulation module. It moves each fish position and shark nose back inside the world, inset by its wall clearance. A moved shark is translated as a whole: nose path, spine and body line. It is called on resize.

**Fish density**: Fish per square meter of world. The fish count is the world area times the fish density, up to the fish cap.

**Fish cap**: The largest fish count. On a screen that would need more fish at the default scale, the scale shrinks instead.

**Shark ratio**: Fish per shark. The shark count is the fish count divided by the shark ratio, rounded up, so there's never less than one shark per shark-ratio fish.

## Running the program

**Standalone mode**: The program started directly, for example by double-clicking the downloaded app, to show it to someone.
_Not to be confused with_: screensaver mode.

**Screensaver mode**: The program started by the OS as the installed screensaver: a `.saver` bundle on macOS, a `.scr` on Windows.
_Not to be confused with_: standalone mode.

**Saver host**: `legacyScreenSaver`, Apple's sandboxed process that loads a third-party `.saver` and creates its views. Its home directory is its container, `~/Library/Containers/com.apple.ScreenSaver.Engine.legacyScreenSaver/Data`. It may read any file but writes only inside the container. It stays running after the saver is dismissed.

**Preview thumbnail**: The small live picture of the saver in System Settings → Screen Saver, a view the saver host creates with `isPreview` set.
_Not to be confused with_: the Preview button, which runs the full-screen saver.

**Main display**: The display with the menu bar. The screen layout comes from its size, and in screensaver mode only it shows Fishes; other displays stay black.

**Saver probe**: The `saver_probe` target, built in the distribution build. It runs the real saver view in a window at the main display's full-screen size and at the preview thumbnail's size, and prints the counts, render size, frames per second and mean frame time. Like the frame probe, it can force the fish cap.
_Not to be confused with_: frame probe, which runs the app's window.

**Raylib owner**: The one saver view per process that holds raylib, which keeps all its state in one global. The most recently started view that shows fish (the preview thumbnail, or a view on the main display) owns it. An older owner releases raylib on its next frame, and every other view draws black. The newest view wins because the saver host creates a new view on every activation and restarts the old ones first, so the newest one is the view on screen.

**Frame pacer**: `FramePacer` in `frame_pacer.h`, raylib-free. The saver paces its frames to the main display's maximum refresh rate, or `SAVER_FALLBACK_REFRESH_RATE` if the display gives none. The host's timer ticks every 1 ms, and a frame is drawn when its period has passed. Deadlines advance by whole periods, so the tick rounding doesn't lower the rate. After a stall the pacer restarts from now instead of drawing a burst.

**Fullscreen reached**: Cocoa's `NSWindowDidEnterFullScreenNotification`, or `FULLSCREEN_TIMEOUT` if the notification never comes. It is not detected from the window size: the window has its final size before the animation ends.

**Frame probe**: The `frame_probe` target. It opens the real fullscreen window and uses the config defaults, not the user settings. `layoutReachingFishCap` makes it reach the fish cap on any screen. It prints the fish and shark counts and the mean frame time.

## Shark body

**Body length (L)**: The shark's nose-to-tail length along the spine. Positions along the body and shape values are given as fractions of L.

**s**: Position along the body as a fraction of L. 0 at the nose, 1 at the tail tip. Negative s lies ahead of the nose. Dimensionless.

**Nose path**: `SharkBody::path`, the positions the nose has traced, with accumulated arc length (`arc` increases toward the nose). It keeps at least L behind the nose and trims the older part. At spawn it is seeded as a straight line of length L along the initial heading.

**Spine**: The shark's centreline, `BodyParams::node_count` nodes at uniform s from the nose (node 0) to the tail tip (the last node). The nodes are first placed on the nose path at arc length s·L behind the nose, so in a turn the body follows the curve the nose has traced. Then front stiffness, the body wave and the length pass are applied.
_Not to be confused with_: nose path, which is dynamics history and has no body wave.

**Body line**: The shark's body as steering sees it: a few points at uniform s along the nose path, from the nose (s = 0) to s = 1, joined by straight segments. It has no body wave, so the animation never feeds back into the dynamics.
_Not to be confused with_: spine, which is the drawn centreline with the body wave.

**Shark contact**: Two sharks' body lines come closer than the contact distance, 0.36 m (two maximum half-widths, 2 · 0.06 L). It stands for two sharks swimming through each other or overlapping significantly. Fins or cephalofoil touching do not count.

**Contact probe**: A headless copy of the main loop, kept outside the repo, that counts shark contacts. Set `N_SHARKS` (10, or 2), use a fixed dt of 1/60 s, and seed with `SetRandomSeed(seed)` for seeds 1–4. Run 120 s per seed and skip the first 5 s. Each frame, sample each segment of one body line at 11 points against the nearest point on the other body line. Count a shark contact each time a pair drops below 0.36 m. The rate is contacts per minute over the 115 s counted. Build each source with its own CMake target's flags.

**Shark avoidance**: The hard step after a shark's steering, before the wall safety filter. It predicts the shark's own nose a few seconds ahead under three options, full left turn, straight and full right turn, against the other sharks' body lines moving straight at their current speed and against the walls. It takes over the commands when a contact is predicted. It predicts through the real `integrate` at a fixed step, so the prediction does not depend on the frame rate.
_Not to be confused with_: shark separation, the soft steering term from `SharkSteeringParams::comfort_range` and `SharkSteeringParams::w_separation`.

**Takeover**: Shark avoidance takes over when the commanded commands' predicted shark clearance is below `SHARK_AVOID_MARGIN`. It then returns full left, straight or full right at `v_min`, whichever scores best.

**Front stiffness**: The front of the drawn spine, from s = 0 to `BodyParams::front_stiff_s`, bends less in a turn than the nose path it follows. Fully rigid at the nose, rising smoothly to fully flexible (normal path-following bend) at `front_stiff_s`. The spine from `front_stiff_s` to the tail stays on the nose path; the front is built forward from `front_stiff_s`, so in a turn the drawn nose sits outside `kin.pos`. It acts only on the drawn spine. The body line stays on the nose path.

**Body wave**: The travelling lateral offset added to each spine node along the local normal: h(s) = A·L·amp(s)·sin(k·s − phase). Small at the head and large at the tail. Parameter values from the Julia shark blog post. It is scaled by the **wave scale** from turn glide.

**Turn glide**: The body wave fades while the shark turns hard, so it glides through the turn. The **wave scale** (`SharkBody::wave_scale`, dimensionless, 1 = full wave) approaches 1 − smoothstep(|r| / full-glide yaw rate) with an exponential lag of time constant τ, which is exact for any dt. It is updated every frame, even at zero amplitude.

**Amplitude envelope (amp(s))**: The smooth curve that scales the body wave along the body, through 0.2, 0.21, 0.23, 0.4, 0.88 and 1.0 at s = 0, 0.2, …, 1.

**Phase**: `SharkBody::phase`, in radians. Each update advances it by ω·dt, with ω = 2π·St·v/(2·A·L). Integrated, not computed as ω·t, so the tail-beat frequency follows speed without jumps.

**Length pass**: A head-to-tail pass after the body wave that resets each spine segment to its rest length L/(node count − 1). The count is `BodyParams::length_passes`.

**Body update**: The first test seam. `updateSharkBody` takes the previous `SharkBody`, the `Kinematics` and dt, and returns the new nose path, phase, wave scale and spine. It works with any dt ≤ 1/30 s.

**Body geometry**: The second test seam. `buildBodyShape` takes the spine and returns a `BodyShape` (outline, rigid parts and dorsal fins) in world meters. Conversion to pixels happens only when drawing.

## Shark shape

**Outline**: The body's left and right edges, one point per spine node at ±w(s)/2 along the local normal. Drawn as a filled triangle strip. "Left" is screen-left of the swimming direction (y down).

**Width profile (w(s))**: The full body width along the body, a smooth curve through the shape values. Widest (0.12 L) at s = 0.25.

**Caudal taper**: The end of the outline, from s ≈ 0.75 to the tail tip. It is the caudal fin seen edge-on from above. There is no separate caudal shape.

**Rigid part**: A shape that does not bend: attached to the spine at its s position and oriented by the local spine tangent. Each is a triangle fan around its attachment point, wound like the outline strip. The shark has five: the cephalofoil, two pectoral fins and two pelvic fins. The dorsal fins are not rigid parts.

**Cephalofoil**: The hammerhead's wide, flat head. A rigid part attached at the nose, span 0.27 L, leading edge 0.01 L ahead of the nose, wing tips swept back to s ≈ 0.07.

**Pectoral fins**: The large paired fins behind the head. Root from s 0.26 to 0.32, span 0.14 L each, tips swept back to s ≈ 0.38.

**Pelvic fins**: The small paired fins near mid-body. Root from s 0.54 to 0.57, span 0.04 L each, tips swept back to s ≈ 0.60.

**Dorsal fins**: The two fins on the back, seen edge-on from above. Each is a thin strip that follows the drawn spine, so it bends with the body: the first from s 0.30 to 0.47, the second from s 0.67 to 0.75. Drawn in the marking colour.

**Fin-root seam**: A line in the marking colour along the root of each pectoral and pelvic fin, where it meets the body.

**Shape values**: The width profile and the rigid-part dimensions, as fractions of L. They were approved by eye against a top-view photo of a scalloped hammerhead.

## Distribution

**Distribution build**: The build that makes the downloadable app and `Fishes.saver`: universal (Apple Silicon and Intel), macOS 11 or later, with raylib and libomp built from source and linked statically, and without `-mcpu=native`. It is separate from the development build, which uses Homebrew's libraries and native CPU flags.

**Saver raylib**: A second raylib build per architecture, from the same pinned source, with our platform backend `distribution/saver_raylib/rcore_saver.c` and without GLFW. Its patch step adds a `PLATFORM_SAVER` branch before `rcore.c`'s `PLATFORM_MEMORY` include. The distribution build passes its install prefix as `FISHES_SAVER_RAYLIB`; the saver targets exist only when that is set.
_Not to be confused with_: Release build, CMake's optimized build type, which `frame_probe` is run from.

**Release**: A version of Fishes published on the GitHub repository's Releases page: a tag `vX.Y.Z` matching the CMake project version, and a `.zip` holding `Fishes.app` and `Fishes.saver` from the distribution build. The zip is made with `ditto -c -k --norsrc --noextattr`: without those flags, `com.apple.provenance` adds `._` entries at its top level.
_Not to be confused with_: Release build.

**Distribution check**: The `distribution_check` target, which runs `distribution/check.sh` on the built app, saver and `.zip`. It prints pass or FAIL per check and exits non-zero if any fails. Its expected values (architectures, CPU baselines, minimum macOS, bundle identifier, bundle files) are written in the script, independent of the build, so a wrong value in the build is caught. A new architecture or bundle file must be added there too.

**CPU baseline**: The CPU flag of the targets compiled with `-ffast-math`, set by the cache variable `FISHES_CPU_FLAGS`. The development build uses `-mcpu=native`. The distribution build uses `-mcpu=apple-m1` for arm64 and `-march=ivybridge` for x86_64.

**Minimum macOS**: 11.0. The executable's slices and every object of the static raylib and libomp archives declare it.

**Version**: `project(Fishes VERSION X.Y.Z)` in the top-level `CMakeLists.txt` is the only source. A `vX.Y.Z` tag on `HEAD` must equal it.

**Bundle identifier**: `io.github.martinfredholm.fishes`. Fixed: changing it makes macOS treat the app as a new one, so friends must approve it again.

## Icon

**Icon spine**: `iconSpine(node_count, length, curve_depth)`, raylib-free. Meters, nose at node 0 = (0, 0), y down, chord along +x. `curve_depth` is in radians: each segment's angle to the chord is depth · cos(2π·s) at the segment's middle s. The spine is an S, point-symmetric about its middle, and straight at depth zero.

**Icon placement**: `fitToIcon(shape, side, margin)`. pixel = meters · scale + offset. It centres the whole `BodyShape` (outline, rigid parts, eye bumps, dorsal fins) in the icon square, with its longer extent filling the square inset by the margin.

**Icon tool**: The `icon_tool` target, run by hand. It draws the shark with the drawing module's shark drawing at the ten macOS iconset sizes and runs `iconutil`. Its output, `resources/Fishes.icns`, is committed. The distribution build copies it and never runs the tool. Its look values are `ICON_LOOK` in the config.
