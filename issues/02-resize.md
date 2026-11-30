# 02: Resize: the world follows the window
Depends on: 01
Covers: R6, R7, R8, R9, R10, R22

## What to build
When the window changes size, for example on leaving fullscreen or resizing afterwards, the world becomes the window size times the unchanged scale. The fish and shark counts don't change. See the spec's design decisions for resizing, keep inside and the minimum window size.

- Add keep inside to the simulation module. It moves fish and sharks back inside the world, inset by each entity's wall clearance. A moved shark is translated as a whole, its nose path and spine included.
- On a resize, recompute the world, apply keep inside, rebuild the grid, and rebuild the seabed at the new size.
- Give the window a minimum size from the config.

## Interfaces
- **Keep inside:** a raylib-free function in the simulation module. It takes the world, the fish, the sharks, and the fish and shark motion params (for the wall clearance), and moves fish and sharks in place.

## Acceptance criteria
- [ ] Unit tests for keep inside, using their own worlds and entities placed outside each side and corner:
  - every fish position and shark nose ends up inside the world, inset by its wall clearance (R7)
  - entities that were inside are unchanged (R8)
  - moved fish keep their heading, speed and yaw rate (R9)
  - a moved shark's nose path and spine move by the nose's offset, and its heading, speed, yaw rate, hunger and target are unchanged (R10)
- [ ] A unit test checks that world-from-window gives the window size times the scale (R6).
- [ ] The build passes and all tests pass.
- [ ] Leaving fullscreen and resizing the window: the seabed fills the window, no fish or shark stays outside, and the counts are unchanged (R22, checked by eye).
- [ ] The window can't be made smaller than the minimum size.
