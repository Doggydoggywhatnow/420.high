# 420.high

A simple, neutral tracker for smoking challenges, written in C with GTK 4.

Create a challenge, pick what you're counting, set a goal, and tap **+** each
time someone finishes one. The app doesn't encourage anything. It just keeps
count of challenges that would happen anyway.

| Black | Dark green | New challenge (White) |
|---|---|---|
| ![Black theme](docs/screenshot-black.png) | ![Dark green theme](docs/screenshot-green.png) | ![New challenge](docs/screenshot-new-white.png) |

## Features

- **Challenge types:** bowls, joints or cigarettes
  - Bowls can be **pipe** or **bong**, filled with **weed** or **tobacco**
- **Goal:** how many each person is going for (1 to 999)
- **People:** an optional comma-separated list of who's competing (defaults to "You").
  You can add or remove people from a challenge later.
- **Stopwatch on every challenge:** starts on the first **+** (or press Start), can be
  paused, resumed and reset. Each person's time is recorded when they reach the goal
  ("DONE IN 4:07"), and the stopwatch stops with "Completed in …" once everyone is done.
  It keeps running even if the app is closed.
- **Per-person counters** with progress bars, a "goal reached" badge and a live
  status line ("Sam leads · 12 bong bowls total")
- **Three themes:** Black, White and Dark green
- **A few settings:** theme, ask before deleting, newest challenges first, delete all
- Data is saved automatically on your device (`~/.local/share/420high/` on Linux)
- Keyboard shortcuts: `Ctrl+N` new challenge, `Ctrl+,` settings, `Ctrl+Q` quit, `Esc` closes dialogs

## Building

GTK 4 runs on Wayland, X11, macOS and Windows, so the same C code works on all of
them. Right now only the Debian/Ubuntu `.deb` package is set up.

### Linux: .deb package

```bash
sudo apt install build-essential cmake pkg-config libgtk-4-dev dpkg-dev
```

```bash
./packaging/build-deb.sh
```

```bash
sudo apt install ./dist/420high_0.2.0_amd64.deb
```

To update, install the newer `.deb` the same way. apt upgrades the installed
version in place, so there's no need to remove the old one first, and your
challenges and settings are kept.

Then start **420.high** from your app menu, or run `420high`. The package works
on both X11 and Wayland sessions; GTK picks the right one automatically. To force
X11, run `GDK_BACKEND=x11 420high`.

The package's dependencies come from the system it was built on. A `.deb` built on
Ubuntu 24.04 needs Ubuntu 24.04+ / Debian 13+. To target older releases (GTK 4.6+,
for example Ubuntu 22.04 or Debian 12), run the script on that release.

### Development build

```bash
cmake -S . -B build && cmake --build build && ./build/420high
```

### Android: .apk

The Android app lives in `android/`. It uses the same C code (`src/model.c`) as the
desktop app, with a native Android screen on top. It targets 64-bit ARM, Android 9+.

```bash
ANDROID_HOME=/path/to/sdk ./packaging/build-apk.sh
```

The required SDK packages are listed at the top of the script. Updates only install
over an existing app if they're signed with the same key
(`~/.android/420high.keystore`, or set `KEYSTORE`), so back that file up.
The APK builds, but the Android screens have not yet been tested on a device.

### macOS and Windows (not packaged yet)

- **macOS:** `brew install gtk4 cmake pkg-config`, then use the development build commands.
- **Windows:** in MSYS2 UCRT64, `pacman -S mingw-w64-ucrt-x86_64-{gtk4,cmake,gcc,pkgconf}`,
  then use the development build commands.

## Project layout

```
src/main.c         app startup, actions and shortcuts
src/model.[ch]     challenge data, text helpers, saving/loading (GKeyFile)
src/theme.[ch]     the three color themes (CSS)
src/ui_main.c      main window and challenge cards
src/ui_dialogs.c   "New challenge" and "Settings" windows
data/              .desktop file, icon, AppStream metadata
packaging/         .deb build script
```

## License

Public domain ([Unlicense](LICENSE)).
