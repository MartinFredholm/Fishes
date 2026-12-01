# Fishes

Fishes fills your Mac's screen with a school of fish and a few hammerhead sharks, seen from above. The fish swim together, keep their distance from each other and scatter when a shark comes close. The sharks hunt them. Nothing to do but watch.

![Fishes running: blue schools of fish and two grey hammerhead sharks on a dark sea](docs/screenshot.jpg)

It runs on any Mac with macOS 11 (Big Sur) or later, Apple Silicon or Intel.

## Install

1. Go to the [Releases page](https://github.com/MartinFredholm/Fishes/releases) and download `Fishes-<version>.zip` from the latest release.
2. Unzip it. Safari does this by itself. With another browser, double-click the `.zip` in your Downloads folder. You get a folder `Fishes-<version>` holding `Fishes.app` and `Fishes.saver`, the screensaver (see [Use it as your screensaver](#use-it-as-your-screensaver)).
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

## Use it as your screensaver

The download also holds `Fishes.saver`, which shows the fish as your screensaver. It does not need `Fishes.app`.

1. Double-click `Fishes.saver` in the `Fishes-<version>` folder in Downloads. macOS asks whether to install the "Fishes" screen saver. Choose to install it for this user only.
2. System Settings opens at **Screen Saver**. Choose **Fishes**, under **Other** at the end of the list.

Like the app, the screensaver is not registered with Apple, so macOS blocks it the first time you choose it. You approve it once:

3. macOS says it cannot open "Fishes". Click **Done**.
4. Open **System Settings → Privacy & Security** and scroll down to **Security**. Next to the line saying "Fishes" was blocked, click **Open Anyway**, then **Open Anyway** again, and enter your Mac password.
5. Go back to **Screen Saver** and choose **Fishes** again. Its small preview shows fish swimming.
6. Click **Preview** to see it full screen. Move the mouse or press a key to stop it.

From now on Fishes starts whenever your screensaver does. It shows on the main display; other displays stay black. On macOS 12 and earlier, the place is called **System Preferences → Desktop & Screen Saver**, on the **Screen Saver** tab.

If **Open Anyway** does not appear, you can approve it from Terminal instead. Open Terminal (in Applications → Utilities), paste this line, press Return, and choose Fishes again:

```
xattr -dr com.apple.quarantine ~/Library/Screen\ Savers/Fishes.saver
```

### Remove the screensaver

1. In **System Settings → Screen Saver**, choose another screen saver.
2. In Finder, choose **Go → Go to Folder…**, paste `~/Library/Screen Savers` and press Return.
3. Drag `Fishes.saver` to the Trash.
4. Quit System Settings. When you open it again, Fishes is no longer in the list.

## Settings

The first time Fishes runs, it writes a settings file here:

```
~/Library/Application Support/Fishes/settings.txt
```

To open it, choose **Go → Go to Folder…** in Finder, paste `~/Library/Application Support/Fishes`, and open `settings.txt` with TextEdit. Each setting has a line `name = value`, with its unit and allowed range written above it. Change a value, save, and restart Fishes. To go back to the defaults, delete the file; Fishes writes a new one at the next start. If a value is not valid, Fishes uses the nearest allowed value or the default, and writes a warning at the top of the file.

The screensaver uses the same file. It only reads it: it never creates the file or writes warnings into it, and shows them on screen for a few seconds instead. A change applies the next time the screensaver starts.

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
