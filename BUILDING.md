# BUILDING.md — building GPlates for Android from source

Target: **Android 16 (API 36)**, `arm64-v8a`, Qt 6.6.3, NDK r27c, JDK 17.
Everything below runs on Linux x86_64 (macOS works with minor path changes).
The short version: `tools/build-apk.sh` does all of it.

## 0. Prerequisites

- **Android SDK** (Android Studio's SDK or cmdline-tools):
  ```bash
  sdkmanager --install "platform-tools" "platforms;android-36" \
      "build-tools;35.0.0" "ndk;27.2.12479018"
  ```
- **JDK 17** — required by the Gradle 8.3 / AGP 7.4 template Qt's packaging
  uses (Temurin 17: <https://adoptium.net>). `JAVA_HOME` must point at it.
- **Qt 6.6.3 for Android + the desktop host kit.** Easiest with aqtinstall
  (no Qt account needed):
  ```bash
  pip install aqtinstall
  aqt install-qt -O "$HOME/Qt" linux android 6.6.3 android_arm64_v8a
  aqt install-qt -O "$HOME/Qt" linux desktop 6.6.3 gcc_64   # host tools live here
  ```
  (The online installer works too — install "Qt 6.6.3 for Android
  ARM64-v8a" plus any desktop Qt 6.6.3; with installer-based kits the host
  tools ship inside the android kit and `--qt-host` is optional.)
- **cmake + ninja**: `pip install cmake ninja` (or your distribution's).
- Optional: **Docker** — the dependency superbuild then runs in the
  reproducible `tools/docker/Dockerfile` image; without Docker the identical
  build steps run natively (`tools/build-deps-native.sh`).
- ~12 GB free disk, ~2 h on 8 cores for a first build.

## 1. The one-command build

```bash
sh tools/build-apk.sh \
    --sdk   "$HOME/Android/Sdk" \
    --ndk   "$HOME/Android/Sdk/ndk/27.2.12479018" \
    --qt    "$HOME/Qt/6.6.3/android_arm64_v8a" \
    --qt-host "$HOME/Qt/6.6.3/gcc_64"
```

Every argument is optional when the standard locations / environment variables
(`ANDROID_SDK_ROOT`, `ANDROID_NDK`, `QT_DIR`, `QT_HOST_DIR`) are set. The
command:

1. fetches the pristine GPlates 2.5 source (GitHub tag archive) into
   `vendor/` and applies the small `#ifdef GPLATES_ANDROID` guards,
2. cross-compiles zlib, SQLite, Boost (system+thread), PROJ, CGAL and GDAL
   into `gplates-android-deps/arm64-v8a` (skipped when already present;
   re-runs are incremental),
3. configures and builds `libgplates_qt.so` with the NDK r27c toolchain
   (native platform android-35 — the newest r27c supports; runs on Android 16),
4. packages the APK with Qt's `androiddeployqt` (Qt runtime, QML modules,
   our manifest/activity/resources, demo data).

Install:

```bash
adb install -r build/android/android-build/build/outputs/apk/debug/*.apk
```

A release build (unsigned unless you pass `--sign`):

```bash
sh tools/build-apk.sh --release --sign ~/my-release.keystore --ksalias gplates
```

## 2. Step by step (what build-apk.sh does)

```bash
sh tools/fetch-gplates.sh                       # 1) source + patches + source list
sh tools/build-deps-native.sh --ndk $ANDROID_NDK  # 2) deps superbuild (or Docker:)
# tools/docker/build-deps.sh

cmake -G Ninja -S native -B build/android \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-35 \
    -DCMAKE_BUILD_TYPE=Release \
    -DQT_DIR=$HOME/Qt/6.6.3/android_arm64_v8a \
    -DQT_HOST_DIR=$HOME/Qt/6.6.3/gcc_64 \
    -DGPLATES_SOURCE_DIR=vendor/GPlates-GPlates-2.5 \
    -DGPLATES_DEPS_DIR=gplates-android-deps/arm64-v8a
cmake --build build/android --parallel

"$QT_HOST_DIR/bin/androiddeployqt" \
    --input build/android/gplates_qt-android-deployment-settings.json \
    --output build/android/android-build \
    --android-platform android-36 --gradle
```

First build compiles ~390 of GPlates' translation units — expect 15–40 min
on 8 cores (the desktop build is similar). Incremental builds are fast.

`python3 tools/validate.py` re-checks the project structure any time.

## 3. CI

`.github/workflows/android-apk.yml` performs exactly the steps above on
`ubuntu-latest` (aqtinstall for Qt, sdkmanager for the SDK, native deps
superbuild, then `tools/build-apk.sh`) and publishes the APK as an artifact —
and as a GitHub Release when a `v*` tag is pushed. Caches cover the Qt
downloads, the dependency prefix and Gradle, so subsequent CI builds take
~30 min.

## Troubleshooting

| Symptom | Fix |
|---|---|
| `QT_DIR must point at a Qt for Android kit` | use the `android_arm64_v8a` kit, not a desktop kit |
| `androiddeployqt: Cannot find …/bin/androiddeployqt` | pass `--qt-host` at the desktop Qt 6.6.3 (aqt kits keep host tools there) |
| Gradle fails with `Unsupported class file major version` | you are not on JDK 17 — `JAVA_HOME` must be JDK 17 (Gradle 8.3 limit) |
| `Could NOT find SQLite3/Boost/CGAL` in the deps build | ensure a clean `gplates-android-deps/` and re-run; the build passes `-DCMAKE_FIND_ROOT_PATH` for the NDK re-rooting |
| linker: missing `proj`/`gdal` | re-run the deps superbuild, check `GPLATES_DEPS_DIR` |
| a kept core file fails to compile (drags an excluded header) | add it to `tools/core-exclusions.txt`, re-run `tools/fetch-gplates.sh`, rebuild |
| `GPLATES_SOURCE_DIR … does not exist` | run `tools/fetch-gplates.sh` (downloads the official GPlates 2.5 tag archive) |
| QML module not found | Qt 6.5+ required; 6.6.3 is the CI-tested version |

## Android 16 / One UI 9 notes

- `targetSdk` 36, `minSdk` 26; adaptive icons, edge-to-edge by default.
- Native code compiles against android-35 (NDK r27c's newest platform);
  it runs on Android 16 devices unchanged — Android guarantees native
  backward compatibility.
- Predictive back and per-app locale need no extra code in v1 (Qt handles).
- S Pen hover → QHoverEvent → live coordinates; DeX: mouse wheel zooms.
