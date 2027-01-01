# =============================================================================
# GPlates for Android — top-level native build.
#
# Builds one Qt Quick application library:
#   libgplates_qt.so  =  Qt6 Quick shell (native/src + qml)
#                    +  GPlates 2.5 core (real sources, subset — see
#                       gplates-core/GPlatesCore.cmake) + cross-compiled deps.
#
# Required cache variables (set from app/build.gradle.kts):
#   QT_DIR            — Qt for Android install prefix (e.g. .../Qt/6.8.2/android_arm64_v8a)
#   GPLATES_DEPS_DIR  — prefix with cross-compiled Boost/CGAL/GDAL/PROJ/zlib
#                       (built by tools/docker/build-deps.sh)
#   GPLATES_SOURCE_DIR— extracted GPlates-GPlates-2.5 source tree
#
# SPDX-License-Identifier: GPL-2.0 — like GPlates itself (see LICENSE).
# =============================================================================
cmake_minimum_required(VERSION 3.21...3.31)

project(gplates-android VERSION 2.5.0 LANGUAGES C CXX)

if(NOT QT_DIR OR NOT EXISTS "${QT_DIR}/lib/cmake/Qt6")
    message(FATAL_ERROR
        "QT_DIR must point at a Qt for Android install "
        "(got '${QT_DIR}'). See BUILDING.md §Qt.")
endif()
if(NOT GPLATES_SOURCE_DIR OR NOT EXISTS "${GPLATES_SOURCE_DIR}/src/gplates_main.cc")
    message(FATAL_ERROR
        "GPLATES_SOURCE_DIR must point at the extracted GPlates-GPlates-2.5 tree "
        "(got '${GPLATES_SOURCE_DIR}'). Run tools/fetch-gplates.sh first.")
endif()
if(NOT GPLATES_DEPS_DIR OR NOT EXISTS "${GPLATES_DEPS_DIR}/lib")
    message(FATAL_ERROR
        "GPLATES_DEPS_DIR must point at the cross-compiled dependency prefix "
        "(got '${GPLATES_DEPS_DIR}'). Run tools/docker/build-deps.sh first.")
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# --- Qt 6 (Quick + Core + Gui + Network + Xml + Svg + OpenGL) ----------------
find_package(Qt6 REQUIRED COMPONENTS Quick Core Gui Network Xml Svg OpenGL)
qt_standard_project_setup()

# --- Cross-compiled third-party dependencies ---------------------------------
include(GPlatesAndroidDeps)   # finds Boost/CGAL/GDAL/PROJ/zlib under GPLATES_DEPS_DIR

# --- GPlates core (subset of the real 2.5 sources, patch-optional) ------------
include(GPlatesCore)          # defines target gplates-core (static)

# --- Our Qt Quick shell + bridge ---------------------------------------------
qt_add_executable(gplates_qt
    src/main.cpp
    src/AndroidBridge.cpp
    src/GPlatesMobileApp.cpp
    src/LayerListModel.cpp
    src/GlobeCanvas.cpp
    src/GlobeRenderer.cpp
    src/CameraController.cpp
    src/TimeController.cpp
    src/FileLoadController.cpp
)

qt_add_qml_module(gplates_qt
    URI org.gplates.mobile
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/components/TopBar.qml
        qml/components/LeftToolbox.qml
        qml/components/TimeScrubber.qml
        qml/components/TouchHud.qml
        qml/components/CanvasOnlyButton.qml
        qml/components/FeatureInfoCard.qml
    SOURCES
        src/GlobeCanvas.h
        src/GlobeRenderer.h
        src/CameraController.h
)

# Qt's androiddeployqt expects a shared library named after the module.
set_target_properties(gplates_qt PROPERTIES
    QT_ANDROID_PACKAGE_NAME "org.gplates.android"
)

target_link_libraries(gplates_qt
    PRIVATE
        Qt6::Quick
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::Xml
        Qt6::Svg
        Qt6::OpenGL
        gplates-core
        GPlatesAndroid::Deps   # Boost + CGAL + GDAL + PROJ + zlib (imported target)
)

target_compile_features(gplates_qt PRIVATE cxx_std_17)
target_compile_options(gplates_qt PRIVATE -fexceptions -frtti -Wall)

# Android: the single activity (GPlatesActivity) extends QtActivity from the same .so.
set_property(TARGET gplates_qt PROPERTY QT_ANDROID_ACTIVITY org.gplates.android.GPlatesActivity)

if(ANDROID)
    target_link_libraries(gplates_qt PRIVATE android log)
endif()

# Bundle sample data from the GPlates source tree (coastlines + rotations demo set).
file(COPY "${GPLATES_SOURCE_DIR}/sample-data/"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/android-build/assets/gplates-sample")
message(STATUS "GPlates Android native build configured (Qt ${Qt6_VERSION})")
