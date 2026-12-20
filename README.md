# WolfGrid

Watch your device as a neon waterfront city. Choose **[Android](android/)** for the mobile dashboard or **[Linux](#linux-desktop)** for the desktop process monitor.

## Android

[**Download WolfGrid Mobile 2.0 APK**](https://github.com/Black7i77/WolfGrid/raw/refs/heads/main/android/downloads/WolfGrid-Mobile-v2.0.apk) · [**Download 1.0 APK**](https://github.com/Black7i77/WolfGrid/raw/refs/heads/main/android/downloads/WolfGrid-Mobile-v1.0.apk) · [Source and previews](android/) · [SHA-256 checksums](android/downloads/SHA256SUMS)

Tap a tower to inspect a reading, pinch to zoom or take a guided flight. Version 2.0 adds Shadow the cyberwolf, rain, storms, a local day and night cycle and an optional live wallpaper. The two Android versions can be installed side by side.

<a href="android/"><img src="android/previews/WolfGrid-Night.jpg" width="340" alt="Shadow overlooking the moonlit Android skyline in WolfGrid 2.0"></a>

## Linux desktop

WolfGrid turns a Linux desktop’s CPU, memory and network activity into a live 3D city. Click a tower to inspect a process group, or press **3** to take a tour. All monitoring runs locally.

[Download WolfGrid 0.1 for Linux x86-64](https://github.com/Black7i77/WolfGrid/releases/download/v0.1/WolfGrid-v0.1-x86_64.AppImage) · [20-second preview](https://github.com/Black7i77/WolfGrid/releases/download/v0.1/WolfGrid-Preview.mp4) · [Checksums](downloads/SHA256SUMS) · [Build from source](#build-from-source)

![WolfGrid demo showing process towers, traffic over a neon river and live graphs](docs/skyline.jpg)

*Demo mode uses simulated data. Press **D** to switch between the demo and your computer’s live readings.*

## Run the AppImage

Use an x86-64 Linux desktop with glibc 2.28 or newer and desktop OpenGL 3.3 or later. WolfGrid includes SDL2, fonts and graphics. It runs without installation or root access.

Run these commands from any folder. They download the AppImage to a new directory in your home folder, check its SHA-256 digest and launch WolfGrid without FUSE.

```sh
(
  set -e
  dest=$(mktemp -d "$HOME/WolfGrid.XXXXXX")
  cd "$dest"
  app=WolfGrid-v0.1-x86_64.AppImage
  curl -fL "https://github.com/Black7i77/WolfGrid/releases/download/v0.1/$app" -o "$app"
  echo "246cf33a2967aed2af2e700712947ed63fef9b87229d1cddeb563bc0463925c9  $app" | sha256sum -c -
  chmod +x "$app"
  printf 'Saved to %s/%s\n' "$dest" "$app"
  "./$app" --appimage-extract-and-run
)
```

If you already saved the file in Downloads, run these two lines instead.

```sh
app="$HOME/Downloads/WolfGrid-v0.1-x86_64.AppImage"
chmod +x "$app" && "$app" --appimage-extract-and-run
```

If the animation feels heavy, press **E** or start with `--eco`. This lowers the internal scene resolution and caps the frame rate at 20 fps. The normal cap is 45 fps. Software rendering with llvmpipe starts in eco mode automatically. Running a 3D scene contributes to your computer's workload, which is included in the readings.

## Controls

| Input | Action |
| --- | --- |
| Left drag or arrow keys | Orbit and tilt |
| Mouse wheel or plus and minus | Zoom, or scroll a tower list |
| Click a mapped tower, its name or its list row | Inspect the group and move the camera to it |
| 1, 2, 3 | Skyline, aerial view and automatic tour |
| T | List the mapped process groups in order of resident memory |
| L | Toggle labels for up to three visible groups |
| D or the status badge | Switch between live readings and a simulated demonstration |
| Space | Pause or resume sampling and animation |
| F or F11 | Toggle fullscreen |
| H | Hide or restore the entire interface |
| E | Toggle eco mode |
| ? or F1 | Open the guide |
| Escape | Close a panel, restore the skyline, exit fullscreen or quit |
| Q | Quit |

## How to read the scene

- **CPU** shows busy time across all logical CPUs from successive samples of `/proc/stat`. More activity brightens the lights. A group's CPU figure is its share of total machine capacity.
- **Memory** uses total minus available RAM from `/proc/meminfo`. The graphs cover the last 45 samples. Tower height responds to the group's combined resident memory on a compressed scale, with additional variation by site and overall memory use. Select a tower for the numeric value.
- **Towers** represent up to 24 of the largest readable groups. Processes with the same Linux task name share a building. Linux may shorten these names or use several names for one application. Shared pages can be counted in more than one process's RSS. Background buildings and street traffic are scenery.
- **Network** uses differences in byte counts from `/proc/net/dev` for all interfaces except loopback. Virtual interfaces may count traffic more than once. Cyan aircraft represent receiving data, pink aircraft represent sending. The aircraft count scales with throughput. Each aircraft is decorative and has no association with an individual connection.
- **CPU temperature** shows the highest reading found among supported CPU or SoC sensors exposed in `/sys/class/hwmon` and `/sys/class/thermal`. “No sensor” means no supported reading is available. The color effect starts at 80 °C. This is a display setting and does not control the hardware.
- **Live mode** is the default. It samples locally about once per second, reads no command-line arguments from other processes and opens no network connections. The app stores the recent samples in memory and does not write a monitoring log. Use demo mode before sharing screenshots if you want to hide your process names.

## Build from source

The source needs a C++17 compiler, GNU Make, SDL2 development headers (2.0.18 or later), and desktop OpenGL development files. The fixture tests use C++17 filesystem support. The source includes the two single-header stb libraries and the font files. On Debian or Ubuntu with these packages available, the build steps are as follows.

```sh
sudo apt install build-essential libsdl2-dev libgl-dev
make -j2
make test
./wolfgrid
```

Keep the executable beside the `assets` directory. The fixture tests use temporary files and leave your system counters untouched. You can also check live readings in a terminal or save a demo frame with the following commands.

```sh
./wolfgrid --probe
./wolfgrid --demo --size 1280x720 --snapshot city.png
./wolfgrid --help
```

The snapshot command needs OpenGL. Without a desktop display it attempts to use the SDL offscreen driver and surfaceless EGL. Availability depends on your SDL and Mesa builds. On systems with this support, `make test-ui` checks click targets and control state changes in an offscreen window. To reproduce the 20-second showcase with FFmpeg, run the following pipeline.

```sh
./wolfgrid --demo --view showcase --time 7.6 --size 1280x720 --record 480 | \
  ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 24 -i - -vf vflip \
  -c:v libx264 -pix_fmt yuv420p -crf 19 -movflags +faststart showcase.mp4
```

## Package a local build

On x86-64 Linux, build the app first. Install squashfs-tools and provide the official [type-2 AppImage runtime](https://github.com/AppImage/type2-runtime). The optional SDL_LIBRARY variable bundles an SDL2 shared library. Otherwise your package uses the destination machine's SDL2 library.

```sh
RUNTIME=/path/to/runtime-x86_64 ./package.sh
```

See [NOTICES.md](NOTICES.md) for dependencies and the prebuilt package configuration.

## Licence

The [WolfGrid Non-Commercial Licence 1.0](LICENSE) allows free personal and educational use, modification and sharing for non-commercial purposes. Keep the notices, credit the project and identify changes. Selling copies or using WolfGrid commercially requires prior written permission. This is a source-available licence.

These terms apply upon adoption as described in the licence. They do not revoke earlier grants. For the previous GPL-3.0-only terms, see the [earlier licensing statement](https://github.com/Black7i77/WolfGrid/blob/501bc5dfef42ec064b501682a12373b2f3914cd5/README.md#licence). [Third-party components](NOTICES.md) retain their own licences.
