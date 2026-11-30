# Glossary

## Entities and dynamics

**Fish**: The 0.25 m schooling prey (boids). `kin.pos` is its body centre. Drawn as a top-down outline with a tail wave, each fish in its own shade of blue.
_Not to be confused with_: shark.

**Shark**: A 3 m scalloped hammerhead (*Sphyrna lewini*), the predator. It is the only entity with a body (spine, body wave, outline and rigid parts).
_Not to be confused with_: fish.

**Kinematics**: An entity's dynamic state (`kinematics.h`): position `pos`, heading angle `phi`, speed `v`, yaw rate `r` and the unit vector `heading`. World frame, meters, y down. A positive yaw rate `r` turns screen-left of the swimming direction (`phi` increases). The dynamics are the source of truth. The shark's body reads them and never feeds back.

**Nose**: For a shark, `kin.pos`. It is the point the dynamics integrate and where the spine starts (s = 0). Eating and targeting measure from it. A shark's separation from other sharks measures from its own nose to their body lines. The drawn nose sways around it by the body wave.
_Not to be confused with_: body centre, which is what `kin.pos` means for fish.

**Wall clearance**: `MotionParams::wall_clearance`, in meters. It moves the walls inward for one entity, in the wall repulsion, the flee wall fade and the safety filter. Shark: `SHARK_HALF_SPAN_AT_PECTORAL_TIPS` (0.6 m), so the drawn body stays inside the window. Fish: 0. It is applied around `kin.pos`.
_Not to be confused with_: `WALL_BUFFER_DIST`, the distance at which wall repulsion starts.

**Flee**: A fish's steering term away from the sharks' body lines within `FISH_FLEE_RANGE`. Its direction comes from all sharks in range. Its strength is always `W_FLEE`, whatever the distance.

**Escape turn**: A fish ahead of a close shark breaks sideways instead of fleeing straight away. Each shark's flee direction bends toward the perpendicular of the shark's heading, on the side of the shark's path the fish is on. The bend grows with how far ahead of the shark the fish is and with closeness, from none at `FISH_ESCAPE_RANGE` to full at contact. `FISH_ESCAPE_RANGE` is the shark's turn radius at top speed (`v_max / r_max`, about 1.9 m), so the shark cannot follow the dodge.
_Not to be confused with_: flee wall fade, which acts after the escape turn.

**Flee wall fade**: Near a wall, the part of the flee that points into the wall fades, each axis on its own. It uses the wall repulsion's ramp: no fade at `WALL_BUFFER_DIST` from the wall, fully gone at the wall. The part along the wall stays, and the flee is normalised after the fade, so it keeps its full strength and cornered fish run along the wall instead of into it.
_Not to be confused with_: wall repulsion, which pushes away from the wall and does not depend on the sharks.

**Hunting**: A shark's target selection, hunger and eating. Target selection picks the closest live fish within sight range. Hunger rises once the eat duration has passed since the last meal and scales the chase. Eating kills the target when it is close and swimming the same way, and resets hunger.

## Modules

**Simulation module**: `simulation`, the raylib-free logic that moves fish and sharks: spatial grid, steering, control and hunting. It does not include the shark body or shark avoidance, which are their own modules.
_Not to be confused with_: drawing module.

**Drawing module**: `drawing`, everything that only affects how things look: fish, shark, blood and seabed drawing, the fish tail phase and blood clouds. It never feeds back into the simulation.
_Not to be confused with_: shark body, which is animation but feeds the body line to steering.

**Config**: `config.h`, the one place for tuning values. It holds every parameter value of the simulation, the drawing and the main loop, plus shark avoidance's horizon, margin and prediction step. It is the developer's file, not something users edit.
_Not to be confused with_: user settings.

**User settings**: The short list of values users will be allowed to change, chosen from the config. Not built yet.
_Not to be confused with_: config.

## Shark body

**Body length (L)**: The shark's nose-to-tail length along the spine, 3.0 m. Positions along the body and shape values are given as fractions of L.

**s**: Position along the body as a fraction of L. 0 at the nose, 1 at the tail tip. Negative s lies ahead of the nose. Dimensionless.

**Nose path**: `SharkBody::path`, the positions the nose has traced, with accumulated arc length (`arc` increases toward the nose). It keeps at least L behind the nose and trims the older part. At spawn it is seeded as a straight line of length L along the initial heading.

**Spine**: The shark's centreline, 24 nodes at uniform s from the nose (node 0) to the tail tip (node 23). The nodes are first placed on the nose path at arc length s·L behind the nose, so in a turn the body follows the curve the nose has traced. Then front stiffness, the body wave and the length pass are applied.
_Not to be confused with_: nose path, which is dynamics history and has no body wave.

**Body line**: The shark's body as steering sees it: a few points at uniform s along the nose path, from the nose (s = 0) to s = 1, joined by straight segments. It has no body wave, so the animation never feeds back into the dynamics.
_Not to be confused with_: spine, which is the drawn centreline with the body wave.

**Shark contact**: Two sharks' body lines come closer than the contact distance, 0.36 m (two maximum half-widths, 2 · 0.06 L). It stands for two sharks swimming through each other or overlapping significantly. Fins or cephalofoil touching do not count.

**Contact probe**: A headless copy of the main loop, kept outside the repo, that counts shark contacts. Set `N_SHARKS` (10, or 2), use a fixed dt of 1/60 s, and seed with `SetRandomSeed(seed)` for seeds 1–4. Run 120 s per seed and skip the first 5 s. Each frame, sample each segment of one body line at 11 points against the nearest point on the other body line. Count a shark contact each time a pair drops below 0.36 m. The rate is contacts per minute over the 115 s counted. Build each source with its own CMake target's flags.

**Shark avoidance**: The hard step after a shark's steering, before the wall safety filter. It predicts the shark's own nose a few seconds ahead under three options, full left turn, straight and full right turn, against the other sharks' body lines moving straight at their current speed and against the walls. It takes over the commands when a contact is predicted. It predicts through the real `integrate` at a fixed step of 1/30 s, so the prediction does not depend on the frame rate.
_Not to be confused with_: shark separation, the soft steering term from `SHARK_COMFORT_RANGE` and `W_SHARK_SEPARATION`.

**Takeover**: Shark avoidance takes over when the commanded commands' predicted shark clearance is below `SHARK_AVOID_MARGIN`. It then returns full left, straight or full right at `v_min`, whichever scores best.

**Front stiffness**: The front of the drawn spine, s = 0 to 0.35, bends less in a turn than the nose path it follows. Fully rigid at the nose, rising smoothly to fully flexible (normal path-following bend) at s = 0.35. The spine from s = 0.35 to the tail stays on the nose path; the front is built forward from s = 0.35, so in a turn the drawn nose sits outside `kin.pos` (13 cm at cruise, 25 cm in the tightest turn). It acts only on the drawn spine. The body line stays on the nose path.

**Body wave**: The travelling lateral offset added to each spine node along the local normal: h(s) = A·L·amp(s)·sin(k·s − phase). Small at the head and large at the tail. Parameters from the Julia shark blog post (A = 0.1, k = 5.3, St = 0.3). It is scaled by the **wave scale** from turn glide.

**Turn glide**: The body wave fades while the shark turns hard, so it glides through the turn. The **wave scale** (`SharkBody::wave_scale`, dimensionless, 1 = full wave) approaches 1 − smoothstep(|r| / full-glide yaw rate) with an exponential lag of time constant τ, which is exact for any dt. Starting values: 0.8 rad/s and τ = 1 s. It is updated every frame, even at zero amplitude.

**Amplitude envelope (amp(s))**: The smooth curve that scales the body wave along the body, through 0.2, 0.21, 0.23, 0.4, 0.88 and 1.0 at s = 0, 0.2, …, 1.

**Phase**: `SharkBody::phase`, in radians. Each update advances it by ω·dt, with ω = 2π·St·v/(2·A·L) = π·v rad/s. Integrated, not computed as ω·t, so the tail-beat frequency follows speed without jumps.

**Length pass**: A head-to-tail pass after the body wave that resets each spine segment to its rest length L/23. The count is `BodyParams::length_passes`.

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
