# BOSS macOS arm64 cross toolchain file (osxcross, Linux host).
#
# Use: cmake -DCMAKE_TOOLCHAIN_FILE=<this file> ...
# The Apple SDK must be bind-mounted at /osxcross/target/SDK/MacOSX15.5.sdk
# (read-only) before any compile step runs. Override SDKROOT on the command
# line to use another path.
#
# The deps and the app both load this file. The compiler paths and
# libboss-rt.a come from the cross toolchain image (runner-image, macos-cross/).

set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR arm64)

if(NOT SDKROOT)
    set(SDKROOT "/osxcross/target/SDK/MacOSX15.5.sdk")
endif()

set(CMAKE_OSX_SYSROOT "${SDKROOT}" CACHE PATH "macOS SDK for cross build")
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "macOS target arch")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.3" CACHE STRING "macOS floor")
set(CMAKE_MACOSX_RPATH ON)

# --- Tools -----------------------------------------------------------------

set(_BOSS_OSXCROSS_BIN "/osxcross/target/bin")
set(CMAKE_C_COMPILER "${_BOSS_OSXCROSS_BIN}/oa64-clang" CACHE FILEPATH "C compiler")
set(CMAKE_CXX_COMPILER "${_BOSS_OSXCROSS_BIN}/oa64-clang++" CACHE FILEPATH "C++ compiler")
set(CMAKE_OBJC_COMPILER "${_BOSS_OSXCROSS_BIN}/oa64-clang" CACHE FILEPATH "ObjC compiler")
set(CMAKE_OBJCXX_COMPILER "${_BOSS_OSXCROSS_BIN}/oa64-clang++" CACHE FILEPATH "ObjC++ compiler")

# LLVM archivers, not the cctools ones. cctools ranlib writes an empty index
# for LTO bitcode, so ld64 finds no symbols in the archive. The LLVM tools
# index bitcode and Mach-O alike, in the Darwin archive format.
foreach(_BOSS_LANG IN ITEMS "" C_COMPILER_ CXX_COMPILER_ OBJC_COMPILER_ OBJCXX_COMPILER_)
    set(CMAKE_${_BOSS_LANG}AR "/usr/bin/llvm-ar" CACHE FILEPATH "ar")
    set(CMAKE_${_BOSS_LANG}RANLIB "/usr/bin/llvm-ranlib" CACHE FILEPATH "ranlib")
endforeach()

# Host triplet of the cctools programs. The darwin version follows the SDK.
# Autotools deps use it as --host and then find <triplet>-cc, -ar and -nm.
file(GLOB _BOSS_CCTOOLS_AR LIST_DIRECTORIES false "${_BOSS_OSXCROSS_BIN}/aarch64-apple-darwin*-ar")
list(LENGTH _BOSS_CCTOOLS_AR _BOSS_CCTOOLS_COUNT)
if(NOT _BOSS_CCTOOLS_COUNT EQUAL 1)
    message(FATAL_ERROR "Expected one aarch64 cctools ar, found: ${_BOSS_CCTOOLS_AR}")
endif()
get_filename_component(TOOLCHAIN_PREFIX "${_BOSS_CCTOOLS_AR}" NAME)
string(REGEX REPLACE "-ar$" "" TOOLCHAIN_PREFIX "${TOOLCHAIN_PREFIX}")

# FORCE: Utils.cmake also runs find_program for these names, and a stale
# cache entry would keep pointing at host tools that cannot read Mach-O.
set(DSYMUTIL_PROGRAM "${_BOSS_OSXCROSS_BIN}/${TOOLCHAIN_PREFIX}-dsymutil" CACHE FILEPATH "dsymutil" FORCE)
set(STRIP_PROGRAM "${_BOSS_OSXCROSS_BIN}/${TOOLCHAIN_PREFIX}-strip" CACHE FILEPATH "strip" FORCE)

unset(_BOSS_LANG)
unset(_BOSS_CCTOOLS_AR)
unset(_BOSS_CCTOOLS_COUNT)
unset(_BOSS_OSXCROSS_BIN)

# BOSS cross runtime: compiler helpers the cross toolchain lacks
# (currently __isPlatformVersionAtLeast for @available checks). The image
# build compiles it into the archive below.
# link_libraries (not *_INIT flags): _INIT only seeds an empty cache, so a
# reconfigure would silently drop the archive.
link_libraries("/osxcross/target/lib/libboss-rt.a")

# Keep the default try-compile target type (executables). Link-based
# configure checks (FindThreads and friends) need real links. CMake knows
# the host cannot run arm64 Mach-O files and does not run them.

# ThinLTO optimizes at link time, which takes far more memory than compiling.
# Limit only the links, so compiles can still use every core:
# - one link at a time
# - a fixed number of LTO threads (default 4, which fits in 8 GB). Set the
#   BOSS_LTO_THREADS environment variable to use more on a bigger builder.
# - a cache, so ld64 maps generated objects from disk instead of holding all
#   of them in memory. Links that share code reuse the entries.
set(CMAKE_JOB_POOLS "link=1")
set(CMAKE_JOB_POOL_LINK "link")
set(_BOSS_LTO_THREADS 4)
if(DEFINED ENV{BOSS_LTO_THREADS})
    set(_BOSS_LTO_THREADS "$ENV{BOSS_LTO_THREADS}")
endif()
add_link_options(
    "LINKER:-mllvm,-threads=${_BOSS_LTO_THREADS}"
    "LINKER:-cache_path_lto,${CMAKE_BINARY_DIR}/lto-cache"
)
unset(_BOSS_LTO_THREADS)

# --- Find rules ------------------------------------------------------------

# Set without a guard: Cereal and LibBGCode pass -DCMAKE_FIND_ROOT_PATH=/,
# and this value must win over it.
#
# Every dep and the app receive the deps prefix as CMAKE_PREFIX_PATH.
set(CMAKE_FIND_ROOT_PATH "${CMAKE_OSX_SYSROOT}" ${CMAKE_PREFIX_PATH})
# ONLY keeps host files out. With BOTH, Boost finds the Linux lzma.h.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# --- Dependency options ----------------------------------------------------

# A toolchain file loads after the -D arguments, so FORCE here overrides the
# options in deps/+<name>/<name>.cmake. Projects without the option ignore it.

# Same two settings as cmake/toolchain-macos-disable-icu.cmake, which native
# deps builds load as their toolchain file.
set(CMAKE_DISABLE_FIND_PACKAGE_ICU ON CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

# wxWidgets: one precompiled header cannot serve C++ and ObjC++ here.
set(wxBUILD_PRECOMP OFF CACHE STRING "" FORCE)
