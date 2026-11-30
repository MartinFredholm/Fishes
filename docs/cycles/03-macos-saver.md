# Cycle 3: macOS `.saver`

Goal: friends install Fishes as their screensaver in System Settings → Screen Saver.

Facts and constraints:
- A macOS screensaver is a `.saver` bundle containing a subclass of `ScreenSaverView` (the ScreenSaver framework). Since macOS Catalina, third-party savers run inside Apple's `legacyScreenSaver` host process (*unverified for the current macOS version*).
- raylib creates its own window through GLFW, so it can't draw into a `ScreenSaverView`. That makes this the riskiest cycle. Research the options before deciding:
  - A native saver that hosts an OpenGL (or Metal) view and runs `simulation` and the drawing there. That means checking whether raylib's `rlgl` can render into a context raylib didn't create.
  - A saver that launches the standalone app fullscreen as a separate process. Check how it behaves with the lock screen, with input and with several monitors.
  - Known open-source raylib or GLFW screensavers, as references.
- The saver draws once per monitor, in a view macOS creates for each one. It also draws a small preview thumbnail in System Settings.
- In screensaver mode macOS ends the saver on input, not the program.
- Known macOS issues with third-party savers, such as savers not being stopped and staying in memory (*unverified*), need checking against the current macOS version.

Reusable from cycle 1: `stepFrame` (one frame, simulate then draw), `screenLayout` (counts and scale from a screen size, so each monitor can get its own) and the `user_settings` text module. `readUserSettings` builds the settings path from `$HOME`, which may point elsewhere in the saver's host (*unverified*; see the deferred item in `docs/roadmap.md`).

Open decisions: the approach (above), the preview thumbnail, multi-monitor behaviour, the fish count per monitor, the settings sheet (none, or a few user settings), and how the `.saver` gets into the release from cycle 2.

Shared facts: see `docs/roadmap.md`.
