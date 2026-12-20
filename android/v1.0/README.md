# WolfGrid Mobile 1.0

An offline Android edition of Wolf Studio’s WolfGrid. The waterfront comes from the original C++ city generator and shaders adapted for WebGL 2. A Java activity supplies the measurements. This build targets Android 14 and declares Android 8.0 as its minimum. Use an updated Android System WebView. The city switches to a still image if 3D setup fails.

## Explore the city

- Drag to orbit and tilt. Pinch to zoom. Skyline resets the camera, Aerial looks down and Tour flies around the waterfront.
- Tap a labelled tower or a reading to inspect its recent history. The panels show up to 60 valid samples. Each graph uses its own scale.
- Open the sliders to switch labels, turn on Eco mode or hide the controls. Tap once to bring the controls back.
- Pause freezes the display and skips chart updates. Leaving the activity stops the sampler.
- Turn the phone sideways for a wider view.

## Measurements and privacy

The six device towers represent used memory, battery charge, internal data volume usage, download rate, upload rate and battery temperature. Height has a base and a variable part. Temperatures use a 0–60 °C visual scale. Transfer rates use a logarithmic scale. Aircraft follow network activity. Street traffic and other scenery are decorative.

Memory usage is total minus available RAM. Storage usage includes reserved space. Rates are changes in device-wide TrafficStats counters over elapsed time. A dash means there is no valid reading yet. The 3D scene adds to the phone's workload. Eco mode limits render resolution and aims for up to 15 fps.

**Towers → Apps** is optional. Choose Open Usage Access and enable WolfGrid in Android settings to map up to 12 apps by foreground time. The app asks Android for its latest daily usage bucket, which may differ from calendar-day totals. Labels can fall back to part of the package ID. Rankings refresh about every 30 seconds and on resume. Use Show device towers to switch back. Revoke Usage Access in Android settings whenever you wish.

The app requests no internet permission. It loads bundled files, has no account or analytics, and keeps measurements in memory. The only special access declared is PACKAGE_USAGE_STATS for the app list. App names can be visible when sharing your screen.

## Build on Linux x86-64

Use Java 21 with keytool, Python 3, curl, unzip and sha256sum. The setup script fetches pinned compiler, framework and signing tools. The small Android compile jar covers the base APIs. Calls to newer public WebView and usage methods use reflection. The shipped model files are ready to package.

```sh
bash tools/setup.sh
read -rs -p 'Local signing password (at least 6 characters) ' WG_PASSWORD
export WG_PASSWORD
bash build.sh
unset WG_PASSWORD
```

The output goes into build/. The first build generates a local wolfgrid.p12 key. Keep it and its password private and backed up. The supplied APK was signed locally. Its private key is excluded from this archive. Installing your own differently signed build over it requires removing the supplied APK first or changing the application ID and fully qualifying the activity class name.

To regenerate assets/geometry.js and assets/shaders.js from the C++ model and GLSL shaders, use g++ with C++17 and run `bash tools/bake.sh` before building. The static fallback is a separate render.

## Checks

The build runs Java counter and string-escaping checks and verifies the signed APK. For UI checks install Python Playwright and Chromium, then run `python3 tests/smoke.py`. Optionally set CHROME to a Chromium executable. The tests open the packaged UI with synthetic readings at three screen sizes, including a deliberately disabled WebGL context. No synthetic readings are built into the app.

Physical-device testing remains open. Check the first network reading after a second, rotate the screen, connect a charger, open and revoke optional Usage Access, and compare motion and heat with Eco mode enabled.
