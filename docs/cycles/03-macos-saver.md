# Cycle 3: macOS `.saver`

Goal: friends install Fishes as their screensaver in System Settings → Screen Saver.

Facts and constraints:
- A macOS screensaver is a `.saver` bundle containing a subclass of `ScreenSaverView` (the ScreenSaver framework). Since macOS Catalina, third-party savers run inside Apple's `legacyScreenSaver` host process (verified on macOS 15.7, 2026-12-01).
- raylib creates its own window through GLFW, so it can't draw into a `ScreenSaverView`. That makes this the riskiest cycle. Research the options before deciding:
  - A native saver that hosts an OpenGL (or Metal) view and runs `simulation` and the drawing there. That means checking whether raylib's `rlgl` can render into a context raylib didn't create.
  - A saver that launches the standalone app fullscreen as a separate process. Check how it behaves with the lock screen, with input and with several monitors.
  - Known open-source raylib or GLFW screensavers, as references.
- The saver draws once per monitor, in a view macOS creates for each one. It also draws a small preview thumbnail in System Settings.
- In screensaver mode macOS ends the saver on input, not the program.
- The saver host stays running after the saver is dismissed. A saver that stops on the `com.apple.screensaver.willstop` notification leaves it at 0 % CPU (verified on macOS 15.7, 2026-12-01).

Reusable from cycle 1: `stepFrame` (one frame, simulate then draw), `screenLayout` (counts and scale from a screen size) and the `user_settings` text module. In the saver host, `$HOME` is the host's sandbox container (verified 2026-12-01).

The decisions and requirements are in `docs/spec.md`.

Shared facts: see `docs/roadmap.md`.
