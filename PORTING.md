# PORTING.md — architecture of the GPlates 2.5 → Android 16 port

This document records, for auditability, exactly how the Android port relates
to the upstream GPlates 2.5 sources, what is kept verbatim, what is adapted,
and what is deferred.

## Design in one paragraph

GPlates 2.5 = Qt-Widgets desktop app (~650 kloc) + Python embedding + heavy
geospatial deps. The port keeps GPlates' **headless core** — the exact subset
the upstream project itself proves is UI-independent via
`src/gplates_demo_no_gui_main.cc` and pyGPlates — and rebuilds the
interactive layer as a Qt 6 Quick (QML) mobile app whose rendering and
interaction language copies Krita's mobile canvas. Nothing is forked:
`tools/apply-patches.sh` adds small `#ifdef GPLATES_ANDROID` guards to the
pristine tree and `tools/apply-patches.sh --revert` restores it.

## Layer map

| Android layer | Upstream GPlates 2.5 counterpart | Status |
|---|---|---|
| `native/src/GPlatesMobileApp.{h,cpp}` reconstruction pipeline | `src/gplates_demo_no_gui_main.cc` workflow: `ReconstructionGraphBuilder` + `ReconstructionGraphPopulator` → `ReconstructionTree::create(graph, time, anchor)` → `ReconstructUtils::reconstruct(...)` | kept verbatim (same calls) |
| File loading (`FileLoadController`) | `FeatureCollectionFileIO::read_feature_collections` pattern; readers via `FeatureCollectionFileFormat::Registry` (GPML/GPMLZ/PLATES line/rotation/Shapefile/GeoJSON-by-OGR) | kept verbatim, dialogs removed |
| Model / property-values / maths / feature-visitors / scribe / global | same modules, same sources | kept verbatim |
| `native/src/GlobeRenderer.{h,cpp}` | new GLES 3 renderer in the spirit of `opengl/GLFilledPolygonsGlobeView` (plate fills via centroid fans) + `gui/Globe` camera semantics | new code |
| `native/src/CameraController.{h,cpp}` | `gui/Globe` + `gui/ViewportZoom` | new code, same semantics |
| `native/src/TimeController.{h,cpp}` | `gui/AnimationController` | new code, same semantics (scrub/play/loop/speed) |
| `native/src/GlobeCanvas.{h,cpp}` gestures | — (new; Krita `KisCanvasNavigationActionStrategy{Touch,NativeGesture}` + `KisCanvasOnlyAction` + brush-HUD pattern) | new code |
| QML shell (`native/qml/**`) | `qt-widgets/ViewportWindow` + dockers | new code (Qt-Widgets desktop UI not portable to touch) |
| Java activity (`native/android-package/src/…/GPlatesActivity.java`) | — | new glue (SAF, JNI), subclassing Qt's `QtActivity`; packaged by `androiddeployqt` via `QT_ANDROID_PACKAGE_SOURCE_DIR` |

## What is excluded and why (`tools/core-exclusions.txt`)

- **Python embedding** — `api/` (Sleeper etc. kept where needed), python
  wrappers, `PythonManager`. Android v1 has no scripting console.
- **QtXmlPatterns / GeoSciML XQuery import** — Qt 6 removed QtXmlPatterns.
  `#ifndef GPLATES_ANDROID` guards in
  `file-io/FeatureCollectionFileFormatRegistry.cc` (see
  `tools/apply-patches.sh` Patch 1). GPML / PLATES / OGR remain.
- **Desktop export writers, rasters, 3-D scalar fields, velocity fields** —
  they need the desktop GL tile pipeline and export dialogs; v1 is a
  viewer/analyser (roadmap below).
- **Layer framework cluster** (`ApplicationState`, `LayerTask*`, proxies,
  topological *visual* resolvers) — the mobile bridge drives
  `ReconstructionGraph/Tree/ReconstructUtils` directly (the headless path),
  so the layer-registry machinery is unnecessary on Android in v1.
- **Hellinger pick dialogs** (`file-io/Hellinger*`) — depend on Qt-Widgets
  dialogs (`qt-widgets/HellingerDialog*`), which are excluded.
- **Qt-Widgets / presentation / gui / opengl / canvas-tools / cli modules** —
  the desktop UI stack; replaced by the QML shell + GLES renderer.

## File access on Android (SAF)

GPlates' readers open plain `QFile`s by path. Android 10+ storage makes raw
paths unusable for user documents, so the port copies SAF documents
(`content://`) into the app's private cache before reading — a robust,
permission-free pattern (the same approach KDE apps use). See
`GPlatesActivity.copyToLocalCache`.

## Android packaging (androiddeployqt)

The APK is packaged by Qt's own `androiddeployqt` (driven by
`tools/build-apk.sh` and CI): it links `libgplates_qt.so`, bundles the Qt
runtime + QML modules (computed by `qmlimportscanner`), and merges
`native/android-package/` — our manifest, the Java activity, resources and
the bundled demo data — into Qt's android template project. The activity is
Java (not Kotlin) because the Qt 6.6 template gradle project compiles Java
sources only; a custom gradle build file cannot be injected through
`QT_ANDROID_PACKAGE_SOURCE_DIR` with Qt 6.6's `copyFileIfNewer` semantics.
The demo data is flattened into `assets/gplates-sample/` with a
build-time `.dirlist` manifest that `AndroidBridge::extractAssetsDir`
consumes — reliable on every Qt/Android combination.

## Qt6 compatibility

GPlates 2.5 targets Qt 5.6. The kept core uses only QtCore/Gui/Network/Xml/
OpenGL APIs that survive in Qt 6; `tools/apply-patches.sh` performs the
mechanical renames (`QString::SkipEmptyParts` → `Qt::SkipEmptyParts`, plus
`#ifdef` guards around the XQuery header includes). The dependency stack
(zlib, SQLite, Boost 1.86, PROJ 9.5 + proj.db, CGAL 5.6 headers, GDAL 3.10
with the vector drivers) is cross-compiled with the NDK r27c superbuild
(`tools/build-deps-native.sh`; the same script runs inside the Docker image).

## Error reporting

`ReadErrorAccumulation` remains the source of truth; the mobile UI shows a
summary line (`FileLoadController`). Desktop's `ReadErrorMessages` rendering
is a straightforward follow-up.

## Roadmap (v1.1+)

1. Feature-identity picks (name/plateId in the HUD) via `FeatureFocus`-style
   hit-testing of `ReconstructedFeatureGeometry`s.
2. Topological *visual layers* on mobile (port `TopologyNetworkResolver` +
   render resolved boundaries/networks).
3. Rasters (GDAL `GdalRasterReader` already cross-compiles in the superbuild).
4. Export writers (GMT/OGR/GPML) once feedback dialogs are designed for touch.
5. Multi-ABI (armeabi-v7a, x86_64 for emulators) — flip `abiFilters`.
6. Krita-parity extras: double-tap reset view, hardware-keyboard shortcuts.

## Verification strategy

- `tools/validate.py` — structural/syntax validation (runs anywhere).
- CI (`.github/workflows/android-apk.yml`) — the complete build: deps
  superbuild → CMake → `androiddeployqt` → installable debug APK artifact.
- The reconstruction pipeline itself is byte-for-byte upstream GPlates code,
  so its behaviour matches desktop GPlates for the same inputs.
