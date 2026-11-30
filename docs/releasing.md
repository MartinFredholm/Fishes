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

The first build downloads raylib and LLVM and takes about 15 minutes. Later builds are quick. The build makes `build-dist/Fishes.app` (universal: arm64 and x86_64) and `build-dist/Fishes-X.Y.Z.zip`.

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

## 5. Look at both architectures

Launch each and check by eye: it enters native fullscreen, it is sharp (full pixel density), and fish and sharks move. Press Esc to quit.

```
open build-dist/Fishes.app
arch -x86_64 build-dist/Fishes.app/Contents/MacOS/Fishes
```

The first line runs the arm64 slice; the second runs the x86_64 slice under Rosetta. Then check that `~/Library/Application Support/Fishes/settings.txt` was read: change a value, for example `fish_cap`, relaunch, and look at the change.

## 6. Commit and tag

```
git commit -am "Release X.Y.Z"
git tag vX.Y.Z
cmake --build build-dist --target distribution_check
git push origin main vX.Y.Z
```

Run the check again after tagging: it now also confirms that the tag matches the version. It rebuilds the `.zip`, so upload this one.

## 7. Create the GitHub release

On the repository page on GitHub, go to **Releases → Draft a new release**.

1. Choose the tag `vX.Y.Z`. The title is `Fishes X.Y.Z`.
2. Attach `build-dist/Fishes-X.Y.Z.zip`.
3. Write a short text: what changed, and a link to the README for installing and the first-time approval, for example:

   > Download `Fishes-X.Y.Z.zip` below. The [README](https://github.com/MartinFredholm/Fishes#readme) explains how to install it and how to open it the first time.

4. Click **Publish release**.

Last, download the `.zip` from the release page in a browser and follow the README once, to confirm that the published file opens.
