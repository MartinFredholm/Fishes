# Releasing Fishes

Run every command from the repository root, on the M1 Pro, with a clean working tree on `main`. `X.Y.Z` stands for the new version throughout.

## 1. Bump the version

In the top-level `CMakeLists.txt`, set the version in the `project` line:

```
project(Fishes VERSION X.Y.Z LANGUAGES CXX)
```

Use semantic versioning. The distribution build reads the version from this line, so this is the only place to change it.

## 2. Build and check

```
cmake -S distribution -B build-dist
cmake --build build-dist
cmake --build build-dist --target distribution_check
```

The first build downloads raylib and LLVM and takes about 15 minutes. Later builds are quick. The build makes `build-dist/Fishes.app` and `build-dist/Fishes.saver` (both universal: arm64 and x86_64), and `build-dist/Fishes-X.Y.Z.zip`, which holds both.

The check prints `pass` or `FAIL` for each item and exits non-zero if any item fails. Every line must read `pass`.

## 3. Run the tests for both architectures

```
cmake --build build-dist --target distribution_tests
```

This runs the test suite twice: arm64 natively and x86_64 under Rosetta. Both runs must pass.

## 4. Measure the frame time

Close other apps, then run three times, on the built-in display:

```
build-dist/arm64/frame_probe
```

Each run must report a mean frame time below 16.7 ms.

Then run the saver probe three times, on the built-in display:

```
build-dist/arm64/saver_probe
```

It covers the screen for about 15 seconds: first the full-screen saver, then the 143 × 80 pt preview thumbnail. It prints the counts, scale, pixel density, frames per second and mean frame time for each, with `pass` or `FAIL`, and exits non-zero if any line fails. Every line must read `pass` in all three runs.

## 5. Look at both architectures

Launch each and check by eye: it enters native fullscreen, it is sharp (full pixel density), and fish and sharks move. Press Esc to quit.

```
open build-dist/Fishes.app
arch -x86_64 build-dist/Fishes.app/Contents/MacOS/Fishes
```

The first line runs the arm64 slice; the second runs the x86_64 slice under Rosetta. Then check that `~/Library/Application Support/Fishes/settings.txt` was read: change a value, for example `fish_cap`, relaunch, and look at the change.

## 6. Look at the screensaver

Install the built saver:

```
open build-dist/Fishes.saver
```

Click **Install** (or **Replace**, if an older Fishes is installed). Then restart the saver hosts, so that none of them still runs an older Fishes:

```
killall legacyScreenSaver
```

In **System Settings → Screen Saver**, choose **Fishes** and check by eye:

1. The thumbnail shows fish swimming, filling it with no bars.
2. **Preview** shows the full-screen saver: sharp, fish and sharks move. Move the mouse to stop it.
3. Start the real screensaver. It looks the same as Preview:

   ```
   open -a ScreenSaverEngine
   ```

Check that the saver stops using the CPU after dismissal. Quit System Settings, because its thumbnail runs in a saver host too. Start the real screensaver, dismiss it, wait at least 5 seconds, then run:

```
top -l 11 -s 1 -stats pid,cpu,command | grep legacyScreenSave
```

`top` cuts the name to `legacyScreenSave`. It prints one line per saver host each second. Ignore the first second's lines. In the other ten, each host's CPU must average below 1.0. Start the screensaver again and check that it starts with a new school, not where it stopped.

Check that the saver reads the settings: in `~/Library/Application Support/Fishes/settings.txt`, lower `fish_cap`, for example to 1000, and click **Preview**. There are visibly fewer, bigger fish. Restore the value.

## 7. Commit and tag

```
git commit -am "Release X.Y.Z"
git tag vX.Y.Z
cmake --build build-dist --target distribution_check
git push origin main vX.Y.Z
```

Run the check again after tagging: it now also confirms that the tag matches the version. It rebuilds the `.zip`, so upload this one.

## 8. Create the GitHub release

On the repository page on GitHub, go to **Releases → Draft a new release**.

1. Choose the tag `vX.Y.Z`. The title is `Fishes X.Y.Z`.
2. Attach `build-dist/Fishes-X.Y.Z.zip`.
3. Write a short text: what changed, and a link to the README for installing and the first-time approval, for example:

   > Download `Fishes-X.Y.Z.zip` below. The [README](https://github.com/MartinFredholm/Fishes#readme) explains how to install it and how to open it the first time.

4. Click **Publish release**.

Last, download the `.zip` from the release page in a browser and follow the README once, for the app and for the screensaver, to confirm that the published files open.
