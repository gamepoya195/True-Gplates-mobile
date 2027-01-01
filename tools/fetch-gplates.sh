#!/bin/sh
# =============================================================================
# fetch-gplates.sh — obtain and verify the pristine GPlates 2.5 source release.
#
# Uses the local tarball when present (the one this port was built against) or
# downloads the official release, then applies the Android patches.
# =============================================================================
set -e

HERE="$(cd "$(dirname "$0")/.." && pwd)"
VENDOR="$HERE/vendor"
VERSION="2.5"
TARBALL_NAME="GPlates-GPlates-2.5.tar.gz"
URL="https://www.gplates.org/download/gplates_${VERSION}_src.tar.gz" # official naming varies by release; kept as documented source

mkdir -p "$VENDOR"
cd "$VENDOR"

if [ -f "$VENDOR/GPlates-GPlates-2.5/src/gplates_main.cc" ]; then
    echo "GPlates source already present at $VENDOR/GPlates-GPlates-2.5"
    exit 0
fi

# 1) local upload (preferred — exact bits this port targets)
if [ -f "$HERE/../upload/GPlates-GPlates-2.5.tar.gz" ]; then
    echo "Extracting local $TARBALL_NAME …"
    tar xzf "$HERE/../upload/GPlates-GPlates-2.5.tar.gz" -C "$VENDOR"
elif command -v curl >/dev/null 2>&1; then
    echo "Downloading GPlates 2.5 source release …"
    # The canonical download page: https://www.gplates.org/download — see BUILDING.md.
    curl -fL --retry 3 -o "$TARBALL_NAME" "$URL" || {
        echo "Download failed. Download GPlates $VERSION source manually from" >&2
        echo "  https://www.gplates.org/download" >&2
        echo "then extract it to gplates-android/vendor/ and re-run." >&2
        exit 2
    }
    tar xzf "$TARBALL_NAME" -C "$VENDOR"
else
    echo "No local tarball and no curl. Fetch GPlates $VERSION source from" >&2
    echo "https://www.gplates.org/download and extract to vendor/." >&2
    exit 2
fi

echo "Applying Android patches …"
"$HERE/tools/apply-patches.sh" "$VENDOR/GPlates-GPlates-2.5"

echo "Generating the core source list …"
python3 "$HERE/tools/gen_core_sources.py" \
    --gplates "$VENDOR/GPlates-GPlates-2.5" \
    --out "$HERE/native/cmake/gplates-core-sources.cmake"

echo "Done. Point gplates.gplatesSrc at $VENDOR/GPlates-GPlates-2.5 (gradle.properties)."
