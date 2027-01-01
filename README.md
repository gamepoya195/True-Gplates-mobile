# GPlates for Android

An **unofficial Android port of GPlates 2.5** ([gplates.org](https://www.gplates.org))
targeting **Android 16 (API 36)** — running natively on **Samsung One UI 9**
devices — with a **Krita-mobile-style touch UI**: full-screen canvas, floating
chrome, pinch zoom + roll, two-finger pan, long-press HUD, canvas-only mode.

> **What this port is.** GPlates 2.5 is a Qt-Widgets desktop application
> (~650 kloc C++, deep ties to CGAL/GDAL/PROJ/Python). This port keeps the
> **real GPlates core** — model, property-values, file-io (GPML / PLATES
> line + rotation / Shapefile / GeoJSON via OGR), maths, and the
> app-logic reconstruction pipeline — and rebuilds the interactive layer as a
> native Qt 6 Quick (QML) mobile app. No Python embedding, no desktop
> Qt-Widgets dialogs, no raster/topology *visual layers* in v1 (see
> [PORTING.md](PORTING.md) for the precise map and roadmap).

![Build](https://img.shields.io/badge/CI-GitHub%20Actions-2088FF?logo=githubactions)
[![Controls](https://img.shields.io/badge/controls-Krita--style%20touch-blue)](CONTROLS.md)
![License](https://img.shields.io/badge/license-GPL--2.0-blue)

## Too lazy to build it yourself?

You don't have to. The repository ships a complete CI pipeline
(`.github/workflows/android-apk.yml`): every push builds the full APK from
source and publishes it — **Releases** on this repo carry ready-to-install
`GPlates-Android-2.5.apk` files (signed, installable; also attached to every
`v*` tag; workflow runs expose the same file as an artifact).

1. Grab the APK from **Releases** (or the latest Actions run).
2. Copy it to your phone (Android 8.0+; arm64 — every modern Samsung).
3. `adb install -r GPlates-Android-2.5.apk` (or tap it in My Files and allow
   "install unknown apps").
4. Open **GPlates** → hamburger ☰ → **Load demo data**.

## Highlights

- Real GPlates 2.5 reconstruction core — same classes the upstream headless
  demo (`gplates_demo_no_gui_main.cc`) uses: `ReconstructionGraphBuilder`,
  `ReconstructionGraphPopulator`, `ReconstructionTree`,
  `ReconstructUtils::reconstruct`.
- Real GPlates file formats: `.gpml`, `.gpml.gz`, `.rot`, `.dat` (PLATES line),
  `.shp`, `.geojson` — read by GPlates' own `FeatureCollectionFileFormat::Registry`
  (Shapefile/GeoJSON via its OGR/GDAL readers, PROJ bundled for CRS work).
- Krita-style controls: one-finger drag = drag globe, pinch = zoom+roll,
  two-finger drag = fast orbit, tap = query, long-press = touch HUD,
  canvas-only mode. Full reference: [CONTROLS.md](CONTROLS.md).
- Reconstruction time scrubber (0 … N Ma) with play/loop/speed — Krita's
  animation-timeline pattern.
- Samsung S Pen hover shows live cursor coordinates; DeX/trackpad supported.
- Bundled demo data from GPlates' own `sample-data/` (matched geometry +
  rotation + shapefile set that visibly moves through geological time).

## Building from source

One command, everything included:

```bash
sh tools/build-apk.sh          # fetch GPlates 2.5 → build deps → build+package APK
```

Prerequisites (see [BUILDING.md](BUILDING.md) for details and one-liners):
Android SDK (platform 36, build-tools, **NDK r27c**), **JDK 17**,
**Qt 6.6.3 for Android** (arm64-v8a) + its desktop host kit
(`pip install aqtinstall` installs both), cmake + ninja. The dependency
superbuild (zlib, SQLite, Boost, PROJ, CGAL, GDAL — all cross-compiled) runs
automatically; with Docker installed it uses the reproducible
`tools/docker/Dockerfile`, otherwise the same build runs natively via
`tools/build-deps-native.sh`.

```bash
adb install -r build/android/android-build/build/outputs/apk/debug/*.apk
```

## Repository layout

```
native/                C++/Qt6: bridge (GPlatesMobileApp), globe canvas + renderer,
                       controllers; QML shell under qml/
native/cmake/          GPlatesCore.cmake (core build), GPlatesAndroidDeps.cmake
native/android-package manifest, Java activity (SAF picker + JNI bridge), res/,
                       bundled demo data (assets, generated)
tools/                 fetch / patch / gen sources / deps superbuild / build-apk
                       (Docker and no-Docker paths) / validate.py
vendor/                extracted GPlates 2.5 source (created by tools/fetch-gplates.sh)
.github/workflows/     CI: builds the APK and publishes Releases
```

The upstream GPlates source is fetched verbatim from the official
[GPlates-GPlates-2.5 tag](https://github.com/GPlates/GPlates/archive/refs/tags/GPlates-2.5.tar.gz)
and adapted only by tiny `#ifdef GPLATES_ANDROID` guards applied at build time
(`tools/apply-patches.sh`) — nothing is forked.

## Controls (Krita-style) — summary

| Gesture              | GPlates mobile            | Krita mobile analogue     |
|----------------------|---------------------------|---------------------------|
| One-finger drag      | Drag globe                | Pan canvas                |
| Pinch                | Zoom + roll view           | Zoom & rotate canvas      |
| Two-finger drag      | Rotate globe fast         | Pan canvas                |
| Tap                  | Query position/features   | Tool invocation           |
| Long press           | Touch HUD                 | Brush HUD                 |
| ⛶ (TopBar)           | Canvas-only mode          | Canvas-only mode          |
| Bottom sheet         | Time scrubber + play      | Animation timeline        |

## License

GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia,
Geological Survey of Norway, Caltech and contributors — **GPL-2.0** (see
[LICENSE](LICENSE)). This Android port derives from GPlates and is likewise
**GPL-2.0**. The port is not affiliated with the GPlates project, the
Krita project, or Samsung.
