#!/bin/sh
# =============================================================================
# apply-patches.sh — minimal, surgical adaptations of the pristine GPlates 2.5
# tree for the Android/Qt6 core build. Idempotent: safe to re-run.
#
# Design rule (PORTING.md): we do NOT fork GPlates. Patches are tiny #ifdef
# GPLATES_ANDROID guards and mechanical Qt6 renames; upstream source remains
# buildable for desktop after reverting (tools/apply-patches.sh --revert).
#
# Usage: tools/apply-patches.sh /path/to/GPlates-GPlates-2.5 [--revert]
# =============================================================================
set -e

SRC="${1:?usage: apply-patches.sh /path/to/GPlates-GPlates-2.5 [--revert]}"
REVERT="${2:-}"

if [ ! -f "$SRC/src/gplates_main.cc" ]; then
    echo "error: $SRC does not look like the GPlates 2.5 source tree" >&2
    exit 1
fi

MARKER=".gplates-android-patched"
if [ "$REVERT" = "--revert" ]; then
    echo "Reverting Android patches in $SRC ..."
    git -C "$SRC" checkout -- . 2>/dev/null || true
    rm -f "$SRC/$MARKER"
    echo "done (git checkout if tree is a git repo; otherwise restore from tarball)."
    exit 0
fi

if [ -f "$SRC/$MARKER" ]; then
    echo "already patched; nothing to do"
    exit 0
fi

cd "$SRC"

# --- Patch 1: GeoSciML/XQuery import path uses QtXmlPatterns (removed in Qt6).
# Guard its registration so the file-format registry can compile for Android.
REG=src/file-io/FeatureCollectionFileFormatRegistry.cc
python3 - "$REG" <<'PYEOF'
import re, sys
p = sys.argv[1]
s = open(p).read()
if "GPLATES_ANDROID" not in s:
    # Wrap the gsml registration call (inside register_default_file_formats).
    s = s.replace(
        "\tregister_file_format(\n\t\t\tGEO_SCIML,",
        "#ifndef GPLATES_ANDROID  // GeoSciML import needs QtXmlPatterns (not in Qt6/Android)\n\tregister_file_format(\n\t\t\tGEO_SCIML,",
        1)
    # Close the guard after the matching register_file_format call: find the
    # end of the gsml block by the next blank line after 'GSML' registration.
    idx = s.find("GEO_SCIML,")
    end = s.find("\n\n", idx)
    if end != -1 and "#ifndef GPLATES_ANDROID" in s[:idx]:
        s = s[:end] + "\n#endif // !GPLATES_ANDROID" + s[end:]
    open(p, "w").write(s)
    print("patched", p)
else:
    print("already patched", p)
PYEOF

# --- Patch 2: Qt6 renamed QString::SkipEmptyParts -> Qt::SkipEmptyParts.
# Mechanical, applied only to files kept by the Android core build.
for f in $(grep -rl "QString::SkipEmptyParts" src \
            --include='*.cc' --include='*.h' \
            | grep -vE "qt-widgets|gui/|presentation/|opengl/|view-operations|canvas-tools|cli/|api/|unit-test"); do
    sed -i 's/QString::SkipEmptyParts/Qt::SkipEmptyParts/g' "$f"
    echo "qt6: $f"
done

# --- Patch 3: QRegExp appears only in files excluded from the core build, but
# guard the two headers that reference it from kept TUs (defensive).
for f in src/file-io/CptReader.h; do
    if grep -q "QRegExp" "$f" 2>/dev/null && ! grep -q "GPLATES_ANDROID" "$f"; then
        sed -i 's/#include <QRegExp>/#ifndef GPLATES_ANDROID\n#include <QRegExp>\n#endif/' "$f"
        echo "guard: $f"
    fi
done

# --- Patch 4: GPlatesModel::Metadata.h includes XQueryUtils via model/Metadata.
# The draw-style system is not part of the Android core; guard the include.
MD=src/model/Metadata.h
if [ -f "$MD" ] && grep -q "XQueryUtils\|QXmlQuery" "$MD" 2>/dev/null && ! grep -q "GPLATES_ANDROID" "$MD"; then
    python3 - "$MD" <<'PYEOF'
import sys
p = sys.argv[1]
s = open(p).read()
s = s.replace('#include "utils/XQueryUtils.h"',
              '#ifndef GPLATES_ANDROID  // XQuery (QtXmlPatterns) is unavailable on Android/Qt6\n#include "utils/XQueryUtils.h"\n#endif')
open(p, "w").write(s)
print("patched", p)
PYEOF
fi

touch "$MARKER"
echo "Android patches applied to $SRC"
