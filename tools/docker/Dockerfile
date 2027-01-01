# =============================================================================
# Dockerfile — cross-compile the GPlates core's third-party dependencies for
# Android (arm64-v8a) with the NDK. This mirrors how KDE/Krita produce their
# Android dependency set: a Linux image, the NDK, and one script per library.
#
# Produces /out/arm64-v8a with include/ + lib/ consumable by the Gradle build
# (gplates.depsDir in gradle.properties).
# =============================================================================
FROM ubuntu:24.04

ARG NDK_VERSION=27.2.12479018
ARG API=36
ARG HOST_TAG=linux-x86_64
ARG ABIS="arm64-v8a"

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build git curl ca-certificates \
        python3 xsltproc bison pkg-config autoconf automake libtool \
        swig unzip zip file sqlite3 patch \
    && rm -rf /var/lib/apt/lists/*

# --- Android NDK -------------------------------------------------------------
RUN curl -fL --retry 3 -o /tmp/ndk.zip \
        "https://dl.google.com/android/repository/android-ndk-r${NDK_VERSION#*r}-linux.zip" || \
    curl -fL --retry 3 -o /tmp/ndk.zip \
        "https://dl.google.com/android/repository/android-ndk-${NDK_VERSION}-linux.zip" && \
    unzip -q /tmp/ndk.zip -d /opt && rm /tmp/ndk.zip
ENV ANDROID_NDK /opt/android-ndk-${NDK_VERSION}
ENV TOOLCHAIN ${ANDROID_NDK}/build/cmake/android.toolchain.cmake

# Per-ABI prefix (single ABI in v1: arm64-v8a; add others in ABIS to widen).
WORKDIR /deps
ENV PREFIX /out/arm64-v8a

# --- helper to run cmake with the NDK toolchain ------------------------------
RUN printf '#!/bin/sh\ncmake -G Ninja "$@"\n  -DCMAKE_TOOLCHAIN_FILE=/opt/android-ndk-%s/build/cmake/android.toolchain.cmake\n  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-%s\n  -DCMAKE_INSTALL_PREFIX=/out/arm64-v8a\n' "${NDK_VERSION}" "${API}" > /usr/local/bin/ndk-cmake \
 && chmod +x /usr/local/bin/ndk-cmake

# --- zlib ----------------------------------------------------------------------
RUN git clone --depth 1 -b v1.3.1 https://github.com/madler/zlib.git \
 && cmake -S zlib -B zlib/build -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$API \
      -DCMAKE_INSTALL_PREFIX=$PREFIX -DBUILD_SHARED_LIBS=OFF \
 && cmake --build zlib/build && cmake --install zlib/build \
 && rm -rf zlib

# --- Boost (headers + system + thread — the pieces GPlates' core links) --------
RUN curl -fL -o /tmp/boost.tar.xz https://archives.boost.io/release/1.86.0/source/boost_1_86_0.tar.xz \
 && tar xf /tmp/boost.tar.xz -C /tmp && cd /tmp/boost_1_86_0 \
 && ./bootstrap.sh --with-libraries=system,thread \
 && ./b2 toolset=clang-android target-os=android link=static variant=release \
      --with-system --with-thread \
      define=BOOST_FILESYSTEM_NO_DEPRECATED \
      -j"$(nproc)" install --prefix=$PREFIX \
 && rm -rf /tmp/boost*

# --- SQLite3 (required by PROJ >= 3.11; no build-without-sqlite mode) -----------
RUN curl -fL -o /tmp/sqlite.zip \
      https://www.sqlite.org/2024/sqlite-amalgamation-3450100.zip \
 && unzip -q /tmp/sqlite.zip -d /tmp \
 && NDK_BIN="/opt/android-ndk-${NDK_VERSION}/toolchains/llvm/prebuilt/linux-x86_64/bin" \
 && "$NDK_BIN/clang" --target=aarch64-linux-android-${API} -O2 -fPIC \
      -c /tmp/sqlite-amalgamation-3450100/sqlite3.c -o /tmp/sqlite3.o \
 && mkdir -p "$PREFIX/include" "$PREFIX/lib" \
 && cp /tmp/sqlite-amalgamation-3450100/sqlite3.h "$PREFIX/include/" \
 && "$NDK_BIN/llvm-ar" rcs "$PREFIX/lib/libsqlite3.a" /tmp/sqlite3.o \
 && rm -rf /tmp/sqlite*

# --- PROJ (required by GDAL) --------------------------------------------------
RUN curl -fL -o /tmp/proj.tar.gz https://download.osgeo.org/proj/proj-9.5.0.tar.gz \
 && tar xf /tmp/proj.tar.gz -C /tmp \
 && cmake -S /tmp/proj-9.5.0 -B /tmp/proj-build -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$API \
      -DCMAKE_INSTALL_PREFIX=$PREFIX -DBUILD_SHARED_LIBS=OFF \
      -DCMAKE_PREFIX_PATH=$PREFIX \
      -DENABLE_TIFF=OFF -DENABLE_CURL=OFF -DBUILD_PROJSYNC=OFF -DBUILD_PROJINFO=OFF \
 && cmake --build /tmp/proj-build && cmake --install /tmp/proj-build \
 && rm -rf /tmp/proj*

# --- CGAL (header-only is enough for GPlates' triangulation usage) ------------
RUN curl -fL -o /tmp/cgal.tar.xz \
      https://github.com/CGAL/cgal/releases/download/v5.6.1/CGAL-5.6.1-library.tar.xz \
 && tar xf /tmp/cgal.tar.xz -C /tmp \
 && cmake -S /tmp/CGAL-5.6.1 -B /tmp/cgal-build -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$API \
      -DCMAKE_INSTALL_PREFIX=$PREFIX \
      -DCGAL_HEADER_ONLY=ON -DWITH_examples=OFF -DWITH_tests=OFF -DWITH_demos=OFF \
 && cmake --build /tmp/cgal-build && cmake --install /tmp/cgal-build \
 && rm -rf /tmp/CGAL* /tmp/cgal*

# --- GDAL (Shapefile/GeoJSON readers + raster; disable what the NDK can't feed) -
RUN curl -fL -o /tmp/gdal.tar.gz https://download.osgeo.org/gdal/3.10.0/gdal-3.10.0.tar.gz \
 && tar xf /tmp/gdal.tar.gz -C /tmp \
 && cmake -S /tmp/gdal-3.10.0 -B /tmp/gdal-build -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$API \
      -DCMAKE_INSTALL_PREFIX=$PREFIX -DBUILD_SHARED_LIBS=OFF \
      -DCMAKE_PREFIX_PATH=$PREFIX \
      -DGDAL_USE_TIFF=OFF -DGDAL_USE_GEOTIFF=OFF -DGDAL_USE_PNG=OFF -DGDAL_USE_JPEG=OFF \
      -DGDAL_USE_CURL=OFF -DGDAL_USE_SQLITE3=OFF -DGDAL_USE_POSTGRESQL=OFF \
      -DGDAL_USE_WEBP=OFF -DGDAL_USE_ZSTD=OFF -DGDAL_USE_SPATIALITE=OFF \
      -DGDAL_ENABLE_DRIVER_GTIFF=OFF -DBUILD_TESTING=OFF \
 && cmake --build /tmp/gdal-build && cmake --install /tmp/gdal-build \
 && rm -rf /tmp/gdal*

# --- bundle -------------------------------------------------------------------
CMD ["sh", "-c", "cd /out && zip -qr /out/gplates-android-deps.zip . && echo done"]
