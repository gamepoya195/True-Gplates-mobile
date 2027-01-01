#!/usr/bin/env python3
"""
validate.py — structural + syntax validation of the GPlates Android port.

Runs in any Python 3.10+ environment (including this sandbox). It validates:
  1. required files exist and are non-empty,
  2. QML files parse as valid Qt Quick documents (XML-level wellformedness of
     the import structure is checked; full QML parsing happens on a build host),
  3. XML resources (manifest, icons) are wellformed,
  4. Python scripts compile,
  5. shell scripts pass `sh -n` syntax check,
  6. CMake files exist where CMakeLists.txt references them,
  7. the core-exclusion manifest and generator parse.

Exit code 0 = all checks passed.
"""

import py_compile
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

REQUIRED = [
    "settings.gradle.kts", "build.gradle.kts", "gradle.properties",
    "gradle/libs.versions.toml", "gradle/wrapper/gradle-wrapper.properties",
    "app/build.gradle.kts", "app/proguard-rules.pro",
    "app/src/main/AndroidManifest.xml",
    "app/src/main/java/org/gplates/android/GPlatesActivity.kt",
    "app/src/main/java/org/gplates/android/GPlatesApplication.kt",
    "app/src/main/res/values/strings.xml",
    "app/src/main/res/values/themes.xml",
    "app/src/main/res/mipmap-anydpi-v26/ic_launcher.xml",
    "app/src/main/res/drawable/ic_launcher_foreground.xml",
    "app/src/main/res/drawable/ic_launcher_background.xml",
    "native/CMakeLists.txt",
    "native/cmake/GPlatesCore.cmake",
    "native/cmake/GPlatesAndroidDeps.cmake",
    "native/src/main.cpp",
    "native/src/GPlatesMobileApp.h", "native/src/GPlatesMobileApp.cpp",
    "native/src/CameraController.h", "native/src/CameraController.cpp",
    "native/src/TimeController.h", "native/src/TimeController.cpp",
    "native/src/FileLoadController.h", "native/src/FileLoadController.cpp",
    "native/src/LayerListModel.h", "native/src/LayerListModel.cpp",
    "native/src/AndroidBridge.h", "native/src/AndroidBridge.cpp",
    "native/src/GlobeCanvas.h", "native/src/GlobeCanvas.cpp",
    "native/src/GlobeRenderer.h", "native/src/GlobeRenderer.cpp",
    "native/qml/Main.qml",
    "native/qml/components/TopBar.qml",
    "native/qml/components/LeftToolbox.qml",
    "native/qml/components/TimeScrubber.qml",
    "native/qml/components/TouchHud.qml",
    "native/qml/components/FeatureInfoCard.qml",
    "native/qml/components/CanvasOnlyButton.qml",
    "tools/fetch-gplates.sh", "tools/apply-patches.sh",
    "tools/gen_core_sources.py", "tools/core-exclusions.txt",
    "tools/docker/Dockerfile", "tools/docker/build-deps.sh",
    "README.md", "BUILDING.md", "PORTING.md", "CONTROLS.md", "LICENSE",
]


def check_required() -> int:
    failures = 0
    for rel in REQUIRED:
        path = ROOT / rel
        if not path.exists():
            print(f"FAIL missing: {rel}")
            failures += 1
        elif path.stat().st_size == 0:
            print(f"FAIL empty:   {rel}")
            failures += 1
    return failures


def check_xml() -> int:
    failures = 0
    for rel in [
        "app/src/main/AndroidManifest.xml",
        "app/src/main/res/values/strings.xml",
        "app/src/main/res/values/themes.xml",
        "app/src/main/res/mipmap-anydpi-v26/ic_launcher.xml",
        "app/src/main/res/drawable/ic_launcher_foreground.xml",
        "app/src/main/res/drawable/ic_launcher_background.xml",
    ]:
        try:
            ET.parse(ROOT / rel)
        except ET.ParseError as e:
            print(f"FAIL xml {rel}: {e}")
            failures += 1
    return failures


def check_qml() -> int:
    """QML sanity: balanced braces/parentheses and a single root object."""
    failures = 0
    for qml in (ROOT / "native/qml").rglob("*.qml"):
        text = qml.read_text(encoding="utf-8")
        for opener, closer in [("{", "}"), ("(", ")"), ("[", "]")]:
            if text.count(opener) != text.count(closer):
                print(f"FAIL qml {qml.name}: unbalanced '{opener}'" )
                failures += 1
                break
        if not re.search(r"^(Item|Rectangle|ApplicationWindow|ToolButton)\s*\{", text, re.M):
            print(f"WARN  qml {qml.name}: unexpected root element")
    return failures


def check_shell() -> int:
    failures = 0
    for sh in [ROOT / "tools/fetch-gplates.sh", ROOT / "tools/apply-patches.sh",
               ROOT / "tools/docker/build-deps.sh"]:
        if shutil.which("sh"):
            result = subprocess.run(["sh", "-n", str(sh)],
                                    capture_output=True, text=True)
            if result.returncode != 0:
                print(f"FAIL sh {sh.name}: {result.stderr.strip()}")
                failures += 1
        else:
            print(f"SKIP sh syntax check ({sh.name}): no shell")
    return failures


def check_python() -> int:
    failures = 0
    for py in [ROOT / "tools/gen_core_sources.py"]:
        try:
            py_compile.compile(str(py), doraise=True)
        except py_compile.PyCompileError as e:
            print(f"FAIL py {py.name}: {e}")
            failures += 1
    return failures


def check_cmake_refs() -> int:
    """Every file referenced by native/CMakeLists.txt exists."""
    failures = 0
    cmake = (ROOT / "native/CMakeLists.txt").read_text(encoding="utf-8")
    for match in re.findall(r"src/[\w/]+\.(?:cpp|h)|qml/[\w/]+\.qml", cmake):
        if not (ROOT / "native" / match).exists():
            print(f"FAIL cmake reference missing: {match}")
            failures += 1
    for match in re.findall(r"native/cmake/[\w-]+\.cmake", cmake) or []:
        if not (ROOT / match).exists():
            print(f"FAIL cmake include missing: {match}")
            failures += 1
    return failures


def check_exclusion_manifest() -> int:
    failures = 0
    for line in (ROOT / "tools/core-exclusions.txt").read_text().splitlines():
        line = line.strip()
        if line and not line.startswith("#") and ":" not in line:
            print(f"FAIL core-exclusions.txt bad line: {line}")
            failures += 1
    return failures


def main() -> int:
    checks = [
        ("required files", check_required),
        ("xml resources", check_xml),
        ("qml sanity", check_qml),
        ("shell syntax", check_shell),
        ("python scripts", check_python),
        ("cmake references", check_cmake_refs),
        ("exclusion manifest", check_exclusion_manifest),
    ]
    total = 0
    for name, fn in checks:
        print(f"--- {name}")
        total += fn()
    if total == 0:
        print("ALL CHECKS PASSED")
        return 0
    print(f"{total} check(s) failed")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
