# Skreensaver 1.3.6

Skreensaver brings 20 native visualizers to Linux and Windows, with optional MilkDrop and Phosphene support. Choose a visualizer, rotate through effects, or let the animation respond to music playing on your system.

## Linux desktop support in 1.3.6

Run `skreensaver --version` without a display to identify the installed executable.
On Pantheon the settings window reads the dark preference at startup. Use
`skreensaver --dark` to request the dark palette on any Linux desktop.

The usual launch reopens the running instance through the session bus.
If that process is unresponsive, `skreensaver --standalone --dark` opens an
independent instance. Close exits this instance. Desktop services can still
use D-Bus for idle detection, appearance and lock state. Avoid running two
automatic timers. Quit an older instance before testing an upgraded build.

* KDE Plasma and other Wayland compositors can use ext-idle-notify.
* GNOME and compatible Wayland sessions can use Mutter IdleMonitor.
* Pantheon, Xfce and other X11 sessions use MIT-SCREEN-SAVER. Install
  `libxcb-screensaver0-dev` on Debian or Ubuntu before configuring CMake.
  Arch includes this extension in `libxcb`. XWayland input alone cannot
  represent the whole desktop.
* Automatic activation requires a working idle source and an unlocked
  session reported by the desktop screensaver service or systemd-logind.
  Preview works independently. Skreensaver does not lock the computer.
* Settings includes a Quit button when there is no system tray.
  After upgrading, click Apply once to refresh older KDE-only autostart entries.

## Native Linux build

Use CMake 3.21 or newer, a C++20 compiler and Qt 6.4 or newer. On elementary
OS based on Ubuntu 24.04, install the build tools and desktop libraries first.

```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config qt6-base-dev libqt6opengl6-dev qt6-wayland libwayland-dev wayland-protocols libxcb1-dev libxcb-screensaver0-dev libglvnd-dev libsdl2-2.0-0 libgdk-pixbuf-2.0-0 pulseaudio-utils
```

On Arch Linux the distribution packages include SDL3 and projectM 4.

```bash
sudo pacman -S --needed base-devel cmake git qt6-base qt6-wayland wayland wayland-protocols libxcb libglvnd sdl3 sdl2-compat libprojectm gdk-pixbuf2
```

Run `bash install.sh` from the source directory, or use these commands.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build --parallel 2
cmake --install build
"$HOME/.local/bin/skreensaver" --version
```

CMake checks the system and any supplied SDL3_DIR, CMAKE_PREFIX_PATH or
PROJECTM_INCLUDE_DIR / PROJECTM_LIBRARY settings first. It can reuse
`$XDG_DATA_HOME/linux-essentials/skreensaver` (default
`~/.local/share/linux-essentials/skreensaver`). On native Linux the first
configure downloads and builds missing SDL 3.2.28 and projectM 4.1.6 sources
from pinned GitHub revisions in the build tree under `_skdeps/`. The SDL3
fallback is static. A private projectM runtime is installed beside the application
under the installation prefix. Keep the build directory to reuse compiled
dependencies. No system libraries are replaced.

* Use `-DSKREENSAVER_FETCH_DEPS=OFF` for offline builds with installed dependencies.
* Use `-DSKREENSAVER_MILKDROP=OFF` to skip projectM unless packaging requires it.
* Use `-DSKREENSAVER_DEPS_JOBS=1` for a low-memory VM. The default is two jobs.
* Run `bash tests/linux-dependencies.sh` for offline dependency tests using small fixture libraries.

## Create Linux packages

Run `./dist-linux.sh` to build the Arch package (`.pkg.tar.zst`), a portable AppDir archive (`.tar.gz`), and an AppImage. The script writes them to `dist-linux/` and does not install Skreensaver. It requires CMake, makepkg, zstd, linuxdeploy, and appimagetool. If `linuxdeploy-plugin-qt` is not on `PATH`, the script downloads the official plugin into the ignored build directory. The tar archive contains an AppDir; extract it and run `AppRun` from its directory.

For audio-reactive visuals, install `libpulse` to provide `parec`. Audio capture works with PulseAudio or PipeWire's PulseAudio server.

```bash
sudo pacman -S --needed libpulse
```

## Use Skreensaver

1. Open **Skreensaver** from the application menu or run `~/.local/bin/skreensaver`.
2. Pick a **Visualizer**, or select **Random** to choose one at each start. Enable **Switch visualizers automatically** and set the **Switch interval** (1–3600 seconds) to rotate through effects. All displays switch together.
3. Choose **Preview** to try the current settings immediately. Press Esc to close the preview.
4. Select **Enable automatic screensaver**, set the **Idle timeout**, and click **Apply**. The default is 300 seconds. Use 5 seconds for a quick test. Applying the settings updates the timer immediately and enables startup at subsequent desktop logins.

When the desktop reports that the idle timeout has elapsed, Skreensaver opens on each display. Mouse movement or keyboard input dismisses it. Your desktop controls screen locking and display power management. To see the animation before the screen locks or turns off, set a shorter idle timeout in Skreensaver. Locking the session closes the animation.

**React to system audio** listens to the default output during a preview or screensaver session. Music from a browser or player drives the animation, and Golden Torus responds to its frequency spectrum. Audio is analyzed in memory. During silence, the visuals use an internal pulse. Skreensaver selects the default output each time a session starts.

**Kaleidoscope** mirrors a flowing particle field into rotating sectors. System audio drives its color, zoom, bursts, and center spectrum ring. Press **S** or **Space** to change the sector count and **C** to change the palette.

**Mindfields** flies through a forest of music-reactive explosions. Playback beats add bursts to the continuous 48-second flight. The scene includes bright flashes, lightning and a barrel roll. In Preview use **L** for background flashes, **R** for rolls, **N** to skip ahead, **Space** for a burst and **1–3** for volume quality. Set `MINDFIELDS_NO_FLASH=1` before launch to suppress background flashes in all modes. The scene uses the built-in audio capture and embedded assets.

**Arcstorm** accelerates two counter-rotating particle beams from 5 to 1000 RPM in four seconds. At a crossing, a recent bass hit can trigger blue-white lightning in the centre. Higher bands flash lime, yellow, red or magenta at the collision point. Enable **React to system audio** for music response. In Preview, use **R** to restart, **Up/Down** for manual speed, **Space** to queue a bass flash and **1–4** to test the four colours at the next crossing.

**Mystical Lights** (Valot) shows four independently animated, grain-textured light paintings. It uses Skreensaver's own playback analysis for bass, midrange, treble and beats; no separate audio capture or SDL2 window is needed. The paintings retain their 1:2 aspect ratio and use five-pixel gaps in a 4×1 landscape or 2×2 portrait layout. In Preview, press **Space** or **R** to smoothly reroll the colour and movement parameters.

**Close** hides the settings window and leaves the timer running. The system tray menu provides **Settings**, **Preview** (using the saved preferences), and **Quit**. When upgrading, quit the running version before launching the new one.

To disable automatic activation, clear **Enable automatic screensaver** and click **Apply**. With the default XDG paths, preferences are stored in `~/.config/Skreensaver/Skreensaver.conf`.

## Windows audio
Enable **React to system audio** and start Preview while audio plays on the default Windows playback device. Windows uses native WASAPI loopback; parec is not required. Check the terminal for WASAPI startup or capture errors.

### Gamepad activity

Enabled by default, **Detect gamepad activity** prevents automatic activation until the full idle timeout has elapsed since the last controller input. Buttons, sticks and triggers are monitored in the background, including held inputs; a 15% analog deadzone filters stick drift. Controller activity dismisses an active saver. USB/Bluetooth hotplug and multiple SDL-mapped controllers are supported. Windows UCRT64 builds require `mingw-w64-ucrt-x86_64-sdl3`. Linux requires access to the controller input devices through the normal desktop session permissions.

## MilkDrop presets (optional)

Linux builds can fetch the library automatically. Arch users can also install it with pacman. The following commands include optional presets and textures.

```bash
sudo pacman -S --needed libprojectm
git clone --depth 1 https://github.com/projectM-visualizer/presets-cream-of-the-crop.git "$HOME/MilkDrop"
git clone --depth 1 https://github.com/projectM-visualizer/presets-milkdrop-texture-pack.git "$HOME/MilkDrop/textures"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/skreensaver
```

Look for **MilkDrop enabled** at configure time. On Windows, point CMake at the projectM 4 development package with CMAKE_PREFIX_PATH and include its runtime DLLs alongside the executable. Use -DSKREENSAVER_MILKDROP=OFF for a build without projectM.

Choose **MilkDrop** under **Visualizer source**, then **Preset folder…** and select the folder containing your .milk files. Subfolders are included. Put optional external textures under textures/ in that folder. Use **Refresh** after adding files. Presets and textures are separate downloads. Compatibility depends on projectM. MilkDrop3 double presets are unsupported.

Search by name or subfolder. Choose an initial preset or Random. The search narrows the dropdown only. **Switch visualizers automatically** shuffles all built-in visualizers (including Arcstorm) and all presets together, once per cycle. A selected .milk preset starts the cycle. Random can start with either kind. With switching off, the MilkDrop dropdown controls playback exclusively. **React to system audio** feeds the captured waveform to projectM. Use Preview and Esc to test, then Apply to save. Choose **Built-in** to return to the built-in visualizers.

Enable **Favorites only** to limit the dropdown, Random, and automatic switching to favorites in the selected folder. Use F and R in Preview to edit favorites.

Run the standalone shuffle test with:
```bash
g++ -std=c++20 tests/milk_order.cpp -o /tmp/skreensaver-order-test && /tmp/skreensaver-order-test
```

### MilkDrop preview keys

- Left and Right step through the preset dropdown in order, wrapping at either end. A search limits manual browsing to matching entries. A manual step restarts the switch timer without reshuffling the automatic cycle.
- Up picks a different random MilkDrop preset. With Favorites only enabled, it picks from favorites.
- Down goes back through the MilkDrop presets already shown in this preview.
- F saves the current preset as a favorite. Favorites appear with a star at the top of the preset dropdown and are saved immediately.
- R removes the current preset from favorites.
- H toggles Hold. The current preset stays on screen until Hold is off, and the switch interval starts again if automatic switching is enabled. A brief “HOLD: On” or “HOLD: Off” message fades away after each press.
- N toggles the preset name at the top. The choice lasts until you toggle it again or quit Skreensaver.
- F1 shows the keyboard shortcuts briefly, then the list fades away.
- F11 toggles between fullscreen and a smaller window. Esc closes Preview.

These shortcuts apply while a MilkDrop preset is on screen in Preview. In an idle session, a key still dismisses the screensaver.

## R4 visualizations (optional)

Choose **R4** under **Visualizer source** and point it to your local `R4.exe`. Keep the scenes in `data/predefine` and the accompanying files in the original R4 directory layout. A build in `build/` picks up `local-r4/R4.exe` automatically. Select **Random** or a specific **R4 scene** before opening Preview. A specific selection limits R4 to that scene for the session and requires a writable R4 directory.

On Linux, Skreensaver starts R4 through Wine on X11 or XWayland with Mesa software rendering. R4 handles its own window and audio input. On a 4K desktop, R4 may draw only part of the screen in fullscreen mode. A 1024 × 768 window gives R4 a smaller drawing area.

## Release packages with projectM

Both release scripts require dynamic projectM 4. Install libprojectm on Arch or
run the following in MSYS2 UCRT64 on the Windows build machine, in addition to
the regular Qt, SDL, CMake, ZIP and Inno Setup 7 build tools.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-libprojectm mingw-w64-ucrt-x86_64-binutils
./dist-windows.sh
```

For Windows users, distribute the x64-setup.exe in dist-windows. The installer
and portable ZIP include the engine and the Skreensaver Aurora starter preset.
The optional download task in Setup fetches Cream of the Crop and the MilkDrop
texture pack directly from pinned projectM repositories on GitHub. Leave the
task unchecked for offline installation. In Settings, choose MilkDrop under Visualizer
source, then Preview or Apply. An existing preset folder preference wins.
The installer uses estimated disk space for the two optional downloads.

On Linux, run ./dist-linux.sh. The Arch package depends on libprojectm.
The AppImage and portable archive include the library. All formats include
the starter preset. VERSION supplies the default package and About version.

For extra files you have permission to redistribute, set WITH_PRESETS=1 and
PRESETS_DIR to a dedicated directory containing .milk files, a textures/
subfolder and applicable notices. The scripts skip hidden files and symlinks.

```bash
WITH_PRESETS=1 PRESETS_DIR="$HOME/MyLicensedPresets" ./dist-linux.sh
WITH_PRESETS=1 PRESETS_DIR="$HOME/MyLicensedPresets" ./dist-windows.sh
```

Linux writes a separate presets tar.zst. Extract it and choose the resulting
MilkDrop folder. Windows includes these files in both payloads and creates
a separate presets ZIP. No external collection is redistributed by default.
