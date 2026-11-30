# Fishes

Fishes fills your Mac's screen with a school of fish and a few hammerhead sharks, seen from above. The fish swim together, keep their distance from each other and scatter when a shark comes close. The sharks hunt them. Nothing to do but watch.

![Fishes running: blue schools of fish and two grey hammerhead sharks on a dark sea](docs/screenshot.jpg)

It runs on any Mac with macOS 11 (Big Sur) or later, Apple Silicon or Intel.

## Install

1. Go to the [Releases page](https://github.com/MartinFredholm/Fishes/releases) and download `Fishes-<version>.zip` from the latest release.
2. Unzip it. Safari does this by itself. With another browser, double-click the `.zip` in your Downloads folder. You get `Fishes.app`.
3. Drag `Fishes.app` into your Applications folder.

## Open it the first time

Fishes is not registered with Apple, so macOS blocks it the first time. You approve it once, and after that it opens normally.

1. Double-click Fishes in Applications. macOS says it cannot open "Fishes". Click **Done**.
2. Open **System Settings → Privacy & Security** and scroll down to **Security**. Next to the line saying "Fishes" was blocked, click **Open Anyway**.
3. Click **Open Anyway** again and enter your Mac password.

Fishes now opens. On macOS 12 and earlier, the place is called **System Preferences → Security & Privacy**, on the **General** tab.

If **Open Anyway** does not appear, you can approve it from Terminal instead. Open Terminal (in Applications → Utilities), paste this line and press Return:

```
xattr -dr com.apple.quarantine /Applications/Fishes.app
```

Then double-click Fishes again.

## Using it

Fishes opens full screen. Move the mouse to see the pointer, which hides again after a moment. Press Esc to quit.

## Settings

The first time Fishes runs, it writes a settings file here:

```
~/Library/Application Support/Fishes/settings.txt
```

To open it, choose **Go → Go to Folder…** in Finder, paste `~/Library/Application Support/Fishes`, and open `settings.txt` with TextEdit. Each setting has a line `name = value`, with its unit and allowed range written above it. Change a value, save, and restart Fishes. To go back to the defaults, delete the file; Fishes writes a new one at the next start. If a value is not valid, Fishes uses the nearest allowed value or the default, and writes a warning at the top of the file.

| Setting | What it does |
|---|---|
| `fish_density` | How closely packed the fish are. A higher value gives more fish, up to `fish_cap`. Past that point, it shows a smaller patch of sea instead, so the fish look bigger. |
| `fish_cap` | The largest number of fish. On a bigger screen, the fish are drawn bigger instead of adding more. |
| `shark_ratio` | How many fish there are per shark. A lower value gives more sharks. |
| `separation` | How strongly fish push away from neighbours that come too close. |
| `cohesion` | How strongly fish swim toward the neighbours they see. Higher keeps the school together. |
| `alignment_time` | How quickly a fish matches the direction and speed of its neighbours. Shorter makes a tighter, more orderly school. |
| `fish_sight_range` | How far a fish sees its neighbours. |
| `comfort_range` | The distance below which fish push apart. |
| `flee_strength` | How strongly fish flee from sharks. |
| `flee_range` | How close a shark comes before fish start to flee. |
| `chase_strength` | How strongly a hungry shark chases the fish it is after. |
| `shark_sight_range` | How far a shark sees fish to hunt. |

### If it runs slowly

If the motion is jerky, lower `fish_cap`, for example to 4000, and restart. This is most likely on an Intel Mac: Fishes was only tested on Apple Silicon.
