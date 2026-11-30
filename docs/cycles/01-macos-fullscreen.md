# Cycle 1: macOS fullscreen in standalone mode

Discussion finished on 2026-11-30. Next step: `/spec`. The terms are defined in `docs/glossary.md`.

## Decided

Display:
- **Native fullscreen:** the app gets its own Space and doesn't change the display mode. Moving the cursor to the bottom edge shows the Dock. Moving it to the top edge shows the menu bar and the title bar with the close button.
- **At start:** it opens straight into fullscreen, on the main monitor (the one with the menu bar).
- **Quitting:** the close button, Cmd+Q or Esc.
- **Mouse cursor:** hidden after about 2 s without movement, shown again on movement.

World and counts:
- **Fish count:** fish density times the world area at startup, up to the fish cap. The defaults are a fish cap of 9000 and a fish density of about 8.5 fish/m², so a 1512 × 982-point MacBook screen gets about 5000 fish.
- **Above the fish cap:** the scale shrinks so the world holds only the fish cap's area, and fish and sharks are drawn bigger.
- **Sharks:** the fish count divided by the shark ratio (default 3000), rounded up.
- **On resize** (for example leaving fullscreen): the scale stays, and the world grows or shrinks with the window. Fish and sharks left outside are moved back inside. The fish and shark counts don't change.

User settings:
- **Values:** fish density, fish cap and shark ratio. The fish boids core: separation, cohesion, alignment, sight range and comfort range. Fish flee strength and range. The shark's chase strength and sight range. The shark's sight range is one value, shared by target selection and the chase.
- **File:** plain `key = value` lines with `#` comments, at `~/Library/Application Support/Fishes/settings.txt`. If it's missing, the program writes it with every default and a comment for each value.
- **Bad values:** unparseable, unknown or out-of-range values fall back to the default or the nearest bound, with a warning. The program always starts.
- **When settings apply:** all of them at the next start.
- **Finding the file:** documented in the README only.

## Facts found

- **Native fullscreen:** raylib has no call for it. `GetWindowHandle()` returns the Cocoa `NSWindow` on macOS. Sending it `toggleFullScreen:` through the Objective-C runtime needs `libobjc`, which is part of macOS (*unverified*). The window enters fullscreen with an animation, so its final size arrives a few frames later. The code must sit behind `#ifdef __APPLE__` so the Windows cycle can supply its own version.
- **Seabed:** `loadSeabed` builds the sand texture and the caustics at the window size, so the seabed has to be rebuilt after a resize.
- **Neighbour grid:** `forFishInCellsAround` queries by range, so any sight range is correct. Larger ranges cost more, roughly with the square of the range.
- **Stress test (2026-11-30):** M1 Pro, Release, no frame cap, the mean of 3 alternating runs of 700 frames after a 20-frame warm-up. The window was 1500 × 800, with the scale raised to match each world area. The pixel cost of a real big screen isn't included.

| Fish | World | Simulation | Whole frame | ≈ fps |
|---|---|---|---|---|
| 4000 | 30 × 16 m | 0.93 ms | 6.8 ms | 147 |
| 5000 | 30 × 19.6 m | 1.09 ms | 8.3 ms | 120 |
| 7000 | 38 × 22 m | 1.65 ms | 10.7 ms | 93 |
| 12,400 | 51 × 29 m | 2.98 ms | 18.4 ms | 54 |
| 16,600 | 69 × 29 m | 3.91 ms | 24.4 ms | 41 |

  Each extra 1000 fish adds about 1.3 ms, mostly single-core drawing. 9000 fish is interpolated at about 75–80 fps.

Shared facts: see `docs/roadmap.md`.
