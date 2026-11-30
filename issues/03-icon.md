# 03: Icon
Depends on: 01
Covers: R8 (icon file), R9 (with the icon), R15, R16, R17, R18, R19, R20

## What to build
The app icon: the real hammerhead from `buildBodyShape` on an S-shaped spine. See `docs/spec.md`.

1. The icon spine function, raylib-free, beside the shark body: n nodes, body length L, curve depth; an S that is point-symmetric about its middle and straight at depth zero (R15–R17).
2. The icon placement function: given a `BodyShape` in meters, an icon square side in pixels and a margin, return the scale and offset that centre the whole shape (outline, rigid parts, dorsal fins) in the square, inset by the margin (R18).
3. Unit tests for both in the existing test suite. They build their own node count, length, depth, side and margin and derive expectations from them, never from the config.
4. An `icon_tool` target in the development build. It opens a hidden raylib window, draws the shark with the drawing module's shark drawing into a render texture at each of the ten sizes, writes an `.iconset`, and runs `iconutil` to make the `.icns` (R19). Its tuning values (curve depth, margin, background) live in the config.
5. Commit the `.icns`. The distribution build copies it into the bundle's resources and the `Info.plist` names it. The distribution check gains the icon key and accepts the icon in the bundle contents (R8, R9).
6. Tune the look with you by eye (R20). This is look-and-feel work: change, rebuild, show the 1024 px image, iterate.

## Interfaces
- `std::vector<Vector2> iconSpine(int node_count, float length, float curve_depth)`: meters, nose at node 0, y down.
- `IconPlacement fitToIcon(const BodyShape &shape, float side, float margin)`: returns a scale [px/m] and an offset [px] from meters to icon pixels.
- The committed icon: `resources/Fishes.icns`.

## Acceptance criteria
- [ ] Tests: every segment of the icon spine has length L/(n − 1) within 1e-4 · L (R15); node i and node n − 1 − i reflect through the midpoint within 1e-4 · L (R16); at depth zero the spine is straight with length L (R17); every point of the shape, after placement, lies inside the square inset by the margin, and the bounding box is centred within 1e-3 · side (R18). Each for at least two node counts and depths.
- [ ] `icon_tool` writes the ten iconset sizes and an `.icns`; the `.icns` is committed (R19).
- [ ] The distribution build's `Fishes.app` shows the icon in Finder, and the distribution check passes with the icon key and contents (R8, R9).
- [ ] The icon's look is approved by you (R20).
- [ ] All existing tests pass; the development build's `fishes` is unchanged apart from the new target.
