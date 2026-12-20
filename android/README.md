# WolfGrid Mobile

WolfGrid turns Android device readings into a 3D waterfront city. Watch traffic cross the bridges, follow the camera through the skyline or tap a tower to inspect a graph.

| Version | Download | Source and build instructions |
| --- | --- | --- |
| **2.0** · Weather, flying shuttles, Shadow and live wallpaper | [Android APK · 4.8 MiB](https://github.com/Black7i77/WolfGrid/raw/refs/heads/main/android/downloads/WolfGrid-Mobile-v2.0.apk) | [Browse 2.0](v2.0/) |
| **1.0** · Original neon skyline and device monitor | [Android APK · 633 KiB](https://github.com/Black7i77/WolfGrid/raw/refs/heads/main/android/downloads/WolfGrid-Mobile-v1.0.apk) | [Browse 1.0](v1.0/) |

Android 8.0 or newer with an updated Android System WebView is recommended. Both versions can be installed together. [Verify the APK checksums](downloads/SHA256SUMS).

<img src="previews/WolfGrid-City.jpg" width="590" alt="Sunset between the original WolfGrid towers"> <img src="previews/WolfGrid-Night.jpg" width="272" alt="Night rain over WolfGrid with Shadow perched above the river">

*City renders from the mobile renderer. The dashboard and phone status bar are hidden.*

## Explore

- **Skyline**, **Aerial** and **Tour** change the camera. Drag to look around or pinch to zoom.
- **Device pulse** shows memory, battery charge, storage, transfer rates and battery temperature. Tap a reading for recent history.
- **Towers → Apps** optionally maps app foreground time to buildings. Android Usage Access is required only for this view. App names and times can be visible in screenshots.
- In **2.0**, open the sliders to switch between Clock, Day, Sunset and Night. Weather is simulated. Storm includes occasional lightning. Tap Shadow to cycle through readings.
- **Preview live wallpaper** in 2.0 opens Android’s wallpaper picker on supported devices. The wallpaper animates pre-rendered views without showing your app activity. Enable Eco mode to reduce rendering work.

## Privacy and testing

The dashboard works offline. Neither APK requests internet access. Measurements stay in memory and 2.0 saves its visual settings locally. You can revoke Usage Access from Android settings.

Both signed test builds have been shown running on an Android phone. Automated interface tests use synthetic readings. Wallpaper operation and performance across other devices are unverified.

## Project

WolfGrid by [Black7i77](https://github.com/Black7i77/WolfGrid) · Wolf Studio

The Android editions adapt the Linux city model and shaders, add an Android data sampler and replace desktop controls with a touch interface. See the [project licence](../LICENSE) and [component notices](../NOTICES.md).
