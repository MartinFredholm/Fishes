# 04: Settings warnings on screen and in the file
Depends on: 03
Covers: R15, R17

## What to build
When parsing gives warnings, show them on screen at startup for the warning display time, and write them into the settings file. See the spec's design decision on warnings.

- Add to the settings module a text function that puts the warnings as `# warning:` lines at the top. It removes the previous `# warning:` lines and keeps every other line unchanged and in order.
- At startup:
  - when there are warnings, rewrite the file with them
  - when there are none and the file holds old warnings, remove them
- Draw a small text overlay listing the warnings for the warning display time, then remove it.

## Acceptance criteria
- [ ] Unit tests for writing warnings:
  - warnings appear at the top as `# warning:` lines
  - previous warning lines are removed
  - every other line is kept unchanged and in order
  - applying it twice with the same warnings equals applying it once
  - no warnings removes old warning lines (R15)
- [ ] The build passes and all tests pass.
- [ ] Starting with `fish_cap = 50000` in the file: the overlay names the correction for a few seconds, and the file gets a `# warning:` line at the top. After fixing the value and restarting, the warning line is gone (R17, checked by hand).
