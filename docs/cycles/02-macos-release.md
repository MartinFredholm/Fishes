# Cycle 2: macOS release

Goal: a friend downloads a file from the GitHub repository's Releases page, opens it, and the app runs in standalone mode without installing anything else.

Open decisions:
- **Packaging:** a `.app` bundle (Info.plist, icon, name), distributed as a `.zip` or a `.dmg`.
- **CPU coverage:** Apple Silicon only, or a universal binary that also runs on Intel Macs. Either way, `-mcpu=native` has to be replaced for release builds, and the frame rate has to be checked on the slower target with `./build/frame_probe`.
- **OpenMP:** bundle `libomp.dylib` inside the app with an rpath fix, link it statically, or drop OpenMP and find another way to parallelise. Friends won't have Homebrew.
- **raylib:** link it statically, or bundle the dylib.
- **Signing:** an unsigned, un-notarized app downloaded from the internet is blocked by Gatekeeper. Friends would have to allow it by hand under System Settings → Privacy & Security. On recent macOS, right-click → Open no longer bypasses it (*unverified*). Developer ID signing and notarization need a paid Apple Developer membership. Ad-hoc signing is free but still triggers the warning.
- **Where it's built:** a GitHub Actions macOS runner on a tag push, or a local build that's uploaded by hand.
- **Versioning:** the tag scheme and what the release page says.
- **README:** cycle 1 decided that the settings file location (`~/Library/Application Support/Fishes/settings.txt`) is documented only in the README. There is no README yet.
- **Linked frameworks:** `native_fullscreen` links AppKit. The `frame_probe` target is a development tool and shouldn't ship.

Shared facts: see `docs/roadmap.md`.
