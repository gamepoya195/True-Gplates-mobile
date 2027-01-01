#!/bin/sh
# =============================================================================
# build-deps.sh — run the NDK superbuild in Docker and export the prefix.
# Produces: gplates-android-deps/arm64-v8a/{include,lib}
# =============================================================================
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$HERE/gplates-android-deps"

docker build -t gplates-android-deps "$HERE/tools/docker"
docker run --rm -v "$HERE:/work" gplates-android-deps sh -c \
    'cp /out/gplates-android-deps.zip /work/ && echo packaged'

mkdir -p "$OUT/arm64-v8a"
unzip -oq "$HERE/gplates-android-deps.zip" -d "$OUT/arm64-v8a"
rm -f "$HERE/gplates-android-deps.zip"

echo "Deps prefix ready: $OUT/arm64-v8a"
echo "Set gplates.depsDir=$OUT/arm64-v8a in gradle.properties."
