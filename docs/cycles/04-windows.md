# Cycle 4: Windows (later)

Notes for when it starts:
- A `.scr` is an `.exe` renamed. Windows starts it with `/s` to run, `/p <hwnd>` to draw the preview into the Settings dialog, and `/c` to configure. One executable can serve both standalone mode and screensaver mode.
- The compiler flags are GCC/Clang style (`-ffast-math`, `-mcpu=native`). MSVC needs equivalents, or the build uses MinGW or clang-cl.
- Raylib's borderless windowed mode is the usual way to fill the screen on Windows. The macOS problem may not occur there (*unverified*).
- SmartScreen warns about an unsigned `.exe` or `.scr`. Code signing certificates cost money.
- Native fullscreen on macOS is the `native_fullscreen` library behind `#ifdef __APPLE__`. Without it, the app should spawn at once in its startup window, but the non-Apple build has never been compiled.
- `readUserSettings` builds a macOS path from `$HOME`. Windows needs its own settings location.
- Testing needs a Windows machine. GitHub Actions can build Windows releases without one.

Shared facts: see `docs/roadmap.md`.
