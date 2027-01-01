# =============================================================================
# GPlatesAndroidDeps.cmake — locates the cross-compiled third-party dependencies
# used by the GPlates 2.5 core: Boost, CGAL, GDAL, PROJ, zlib.
#
# The prefix is produced by tools/docker/build-deps.sh (NDK superbuild) and passed
# in via GPLATES_DEPS_DIR. Everything is exposed through one imported interface
# target: GPlatesAndroid::Deps
# =============================================================================
include_guard(GLOBAL)

if(NOT EXISTS "${GPLATES_DEPS_DIR}/lib")
    message(FATAL_ERROR "GPLATES_DEPS_DIR ('${GPLATES_DEPS_DIR}') has no lib/ — run tools/docker/build-deps.sh")
endif()

set(_deps_prefix "${GPLATES_DEPS_DIR}")

# --- zlib ----------------------------------------------------------------------
find_library(ZLIB_LIB z PATHS "${_deps_prefix}/lib" NO_DEFAULT_PATH)
add_library(dep_zlib STATIC IMPORTED)
set_target_properties(dep_zlib PROPERTIES IMPORTED_LOCATION "${ZLIB_LIB}")
target_include_directories(dep_zlib INTERFACE "${_deps_prefix}/include")

# --- Boost (headers + system; GPlates core needs headers, system, thread) -------
set(Boost_NO_SYSTEM_PATHS ON)
set(BOOST_ROOT "${_deps_prefix}")
list(APPEND CMAKE_PREFIX_PATH "${_deps_prefix}")
find_package(Boost 1.74 REQUIRED COMPONENTS system thread)

# --- CGAL (header-only usage in GPlates: constrained Delaunay triangulation) ----
find_package(CGAL REQUIRED COMPONENTS Header-only)

# --- PROJ ------------------------------------------------------------------------
find_library(PROJ_LIB proj PATHS "${_deps_prefix}/lib" NO_DEFAULT_PATH)
add_library(dep_proj STATIC IMPORTED)
set_target_properties(dep_proj PROPERTIES IMPORTED_LOCATION "${PROJ_LIB}")
target_include_directories(dep_proj INTERFACE "${_deps_prefix}/include")

# --- GDAL ------------------------------------------------------------------------
find_library(GDAL_LIB gdal PATHS "${_deps_prefix}/lib" NO_DEFAULT_PATH)
add_library(dep_gdal SHARED IMPORTED)
set_target_properties(dep_gdal PROPERTIES IMPORTED_LOCATION "${GDAL_LIB}")
target_include_directories(dep_gdal INTERFACE "${_deps_prefix}/include")

# --- Aggregated interface target --------------------------------------------------
add_library(GPlatesAndroid::Deps INTERFACE IMPORTED)
target_link_libraries(GPlatesAndroid::Deps INTERFACE
    dep_zlib dep_proj dep_gdal Boost::boost Boost::system Boost::thread CGAL::CGAL)
target_include_directories(GPlatesAndroid::Deps INTERFACE "${_deps_prefix}/include")

message(STATUS "GPlates Android deps: prefix=${_deps_prefix}")
message(STATUS "  zlib=${ZLIB_LIB}")
message(STATUS "  proj=${PROJ_LIB}")
message(STATUS "  gdal=${GDAL_LIB}")
