# build.cmake — Cross-platform build orchestrator for PrusaSlicer (BOSS)
#
# Usage:
#   cmake -P build.cmake                         # Build deps + slicer
#   cmake -P build.cmake -- --target deps        # Build deps only
#   cmake -P build.cmake -- --target slicer      # Build slicer only (deps must exist)
#   cmake -P build.cmake -- --target install     # Build slicer + assemble .app (macOS)
#   cmake -P build.cmake -- --arch x86_64        # Override architecture
#   cmake -P build.cmake -- --build-type Debug   # Override build type
#   cmake -P build.cmake -- --no-tests           # Skip building unit tests
#   cmake -P build.cmake -- --os macos --arch arm64 --toolchain <file>  # Cross-compile for macOS (Linux host)

cmake_minimum_required(VERSION 3.21)

# --- Parse arguments ---
set(BUILD_TARGET "all")
set(BUILD_ARCH "")
set(BUILD_OS "")
set(BUILD_TOOLCHAIN_FILE "")
set(BUILD_TYPE "Release")
set(BUILD_TESTS "ON")

set(_i 0)
while(_i LESS ${CMAKE_ARGC})
    set(_arg "${CMAKE_ARGV${_i}}")
    if(_arg STREQUAL "--target")
        math(EXPR _i "${_i} + 1")
        set(BUILD_TARGET "${CMAKE_ARGV${_i}}")
    elseif(_arg STREQUAL "--arch")
        math(EXPR _i "${_i} + 1")
        set(BUILD_ARCH "${CMAKE_ARGV${_i}}")
    elseif(_arg STREQUAL "--os")
        math(EXPR _i "${_i} + 1")
        set(BUILD_OS "${CMAKE_ARGV${_i}}")
    elseif(_arg STREQUAL "--toolchain")
        math(EXPR _i "${_i} + 1")
        # Absolute: the deps and the app configure in different directories.
        get_filename_component(BUILD_TOOLCHAIN_FILE "${CMAKE_ARGV${_i}}"
            ABSOLUTE BASE_DIR "${CMAKE_CURRENT_BINARY_DIR}")
    elseif(_arg STREQUAL "--build-type")
        math(EXPR _i "${_i} + 1")
        set(BUILD_TYPE "${CMAKE_ARGV${_i}}")
    elseif(_arg STREQUAL "--no-tests")
        set(BUILD_TESTS "OFF")
    endif()
    math(EXPR _i "${_i} + 1")
endwhile()

# --- Detect platform and architecture ---
set(SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(DEPS_DESTDIR "${SOURCE_DIR}/deps/build/destdir")
set(BUILD_DIR "${SOURCE_DIR}/build")
set(INSTALL_DIR "${BUILD_DIR}/PrusaSlicer")
set(DEPS_PREFIX "${DEPS_DESTDIR}/usr/local")

cmake_host_system_information(RESULT HOST_ARCH QUERY OS_PLATFORM)

if(NOT BUILD_ARCH)
    set(BUILD_ARCH "${HOST_ARCH}")
endif()

# Target OS defaults to the host. Override with --os to cross-compile.
if(NOT BUILD_OS)
    if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
        set(BUILD_OS "macos")
    elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
        set(BUILD_OS "windows")
    elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
        set(BUILD_OS "linux")
    else()
        message(FATAL_ERROR "Unsupported platform: ${CMAKE_HOST_SYSTEM_NAME}")
    endif()
endif()

if(NOT BUILD_OS STREQUAL "macos" AND NOT BUILD_OS STREQUAL "windows" AND NOT BUILD_OS STREQUAL "linux")
    message(FATAL_ERROR "Unsupported --os: ${BUILD_OS} (expected macos, windows, or linux)")
endif()

# Determine preset name
if(BUILD_OS STREQUAL "macos")
    if(BUILD_ARCH STREQUAL "aarch64")
        set(BUILD_ARCH "arm64")
    endif()
    set(PRESET "macos-${BUILD_ARCH}")
elseif(BUILD_OS STREQUAL "windows")
    set(PRESET "windows-x64")
elseif(BUILD_OS STREQUAL "linux")
    if(BUILD_ARCH STREQUAL "aarch64" OR BUILD_ARCH STREQUAL "arm64")
        set(PRESET "linux-aarch64")
    else()
        set(PRESET "linux-x86_64")
    endif()
endif()

# Cross-compiling for Windows from another host needs a toolchain file.
set(WINDOWS_CROSS OFF)
if(BUILD_OS STREQUAL "windows" AND NOT CMAKE_HOST_WIN32)
    set(WINDOWS_CROSS ON)
    if(NOT BUILD_TOOLCHAIN_FILE)
        message(FATAL_ERROR
            "--os windows on this host needs --toolchain "
            "cmake/boss/toolchain-windows-x64-clangcl.cmake")
    endif()
endif()

# Determine parallel job count. CMAKE_BUILD_PARALLEL_LEVEL limits it, for the
# app and for each dependency.
cmake_host_system_information(RESULT NCORES QUERY NUMBER_OF_LOGICAL_CORES)
if(DEFINED ENV{CMAKE_BUILD_PARALLEL_LEVEL})
    set(NCORES "$ENV{CMAKE_BUILD_PARALLEL_LEVEL}")
endif()

message(STATUS "Platform:  ${CMAKE_HOST_SYSTEM_NAME}")
message(STATUS "Arch:      ${BUILD_ARCH}")
message(STATUS "Preset:    ${PRESET}")
message(STATUS "Target:    ${BUILD_TARGET}")
message(STATUS "OS:        ${BUILD_OS}")
if(BUILD_TOOLCHAIN_FILE)
    message(STATUS "Toolchain: ${BUILD_TOOLCHAIN_FILE}")
endif()
message(STATUS "Jobs:      ${NCORES}")

# --- Helper: run a command and abort on failure ---
macro(run_command)
    execute_process(
        COMMAND ${ARGN}
        RESULT_VARIABLE _rc
    )
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "Command failed (exit ${_rc}): ${ARGN}")
    endif()
endmacro()

# --- Build deps ---
if(BUILD_TARGET STREQUAL "all" OR BUILD_TARGET STREQUAL "deps")
    message(STATUS "")
    message(STATUS "=== Building dependencies ===")

    set(DEPS_BUILD_DIR "${SOURCE_DIR}/deps/build")
    file(MAKE_DIRECTORY "${DEPS_BUILD_DIR}")

    # Deps cmake args
    set(DEPS_CMAKE_ARGS
        -DDESTDIR=${DEPS_DESTDIR}
        -DCMAKE_BUILD_TYPE=${BUILD_TYPE}
        # BOSS sets no SLIC3R_SENTRY_DSN, so the app never links sentry.
        -DPrusaSlicer_deps_PACKAGE_EXCLUDES=sentry
        -DDEP_MAX_THREADS=${NCORES}
    )

    if(WINDOWS_CROSS)
        list(APPEND DEPS_CMAKE_ARGS
            -GNinja
            "-DCMAKE_TOOLCHAIN_FILE=${BUILD_TOOLCHAIN_FILE}"
            # MSVC builds also build Debug libraries; a cross build ships none.
            -DDEP_DEBUG=OFF
        )
        set(ENV{CMAKE_TOOLCHAIN_FILE} "${BUILD_TOOLCHAIN_FILE}")
        set(ENV{BOSS_CROSS_QUIET} 1)
    elseif(BUILD_OS STREQUAL "windows")
        list(APPEND DEPS_CMAKE_ARGS -GNinja)
        list(APPEND DEPS_CMAKE_ARGS "-DCMAKE_TOOLCHAIN_FILE=${SOURCE_DIR}/cmake/toolchain-msvc-ninja.cmake")
    endif()

    if(BUILD_OS STREQUAL "macos")
        list(APPEND DEPS_CMAKE_ARGS
            -DOPENSSL_ARCH=darwin64-${BUILD_ARCH}-cc
            -DCMAKE_OSX_ARCHITECTURES:STRING=${BUILD_ARCH}
            -DCMAKE_OSX_DEPLOYMENT_TARGET=11.3
        )
        if(BUILD_TOOLCHAIN_FILE)
            # Cross build. The environment variable reaches deps that run
            # their own cmake command and drop the argument (zstd).
            list(APPEND DEPS_CMAKE_ARGS "-DCMAKE_TOOLCHAIN_FILE=${BUILD_TOOLCHAIN_FILE}")
            set(ENV{CMAKE_TOOLCHAIN_FILE} "${BUILD_TOOLCHAIN_FILE}")
        else()
            list(APPEND DEPS_CMAKE_ARGS "-DCMAKE_TOOLCHAIN_FILE=${SOURCE_DIR}/cmake/toolchain-macos-disable-icu.cmake")
        endif()
    endif()

    # Configure deps
    message(STATUS "Configuring dependencies...")
    run_command(
        ${CMAKE_COMMAND} ${SOURCE_DIR}/deps ${DEPS_CMAKE_ARGS}
        WORKING_DIRECTORY "${DEPS_BUILD_DIR}"
    )

    # Build deps
    message(STATUS "Building dependencies...")
    run_command(
        ${CMAKE_COMMAND} --build "${DEPS_BUILD_DIR}" --parallel ${NCORES}
    )

    # The app, built next with --target all, keeps its warnings.
    unset(ENV{BOSS_CROSS_QUIET})

    message(STATUS "Dependencies built successfully.")
endif()

# --- Build slicer ---
if(BUILD_TARGET STREQUAL "all" OR BUILD_TARGET STREQUAL "slicer" OR BUILD_TARGET STREQUAL "install")
    # Verify deps exist
    if(NOT EXISTS "${DEPS_PREFIX}")
        message(FATAL_ERROR
            "Dependencies not found at ${DEPS_PREFIX}\n"
            "Run: cmake -P build.cmake -- --target deps"
        )
    endif()

    message(STATUS "")
    message(STATUS "=== Building slicer ===")

    # Configure
    message(STATUS "Configuring slicer (preset: ${PRESET})...")
    # Set CMAKE_INSTALL_PREFIX to match the --install --prefix used below:
    # some install() destinations (e.g. resources) are written as
    # "${CMAKE_INSTALL_PREFIX}/..." rather than a relative path, which bakes
    # in an absolute destination at configure time that --install --prefix
    # cannot relocate afterward.
    set(_slicer_configure_args
        ${CMAKE_COMMAND} --preset ${PRESET}
        "-DCMAKE_BUILD_TYPE=${BUILD_TYPE}"
        "-DCMAKE_INSTALL_PREFIX=${INSTALL_DIR}"
        "-DSLIC3R_BUILD_TESTS=${BUILD_TESTS}"
    )
    if(BUILD_TOOLCHAIN_FILE)
        list(APPEND _slicer_configure_args "-DCMAKE_TOOLCHAIN_FILE=${BUILD_TOOLCHAIN_FILE}")
    endif()
    run_command(${_slicer_configure_args})

    # Build
    message(STATUS "Building slicer...")
    run_command(${CMAKE_COMMAND} --build --preset ${PRESET})

    message(STATUS "Slicer built successfully.")
endif()

# --- Install (.app assembly on macOS, binary install elsewhere) ---
if(BUILD_TARGET STREQUAL "install")
    message(STATUS "")
    message(STATUS "=== Installing ===")

    run_command(
        ${CMAKE_COMMAND} --install "${BUILD_DIR}" --prefix "${INSTALL_DIR}"
    )

    # Assemble the .app bundle on macOS. src/slic3r-app-launcher/CMakeLists.txt
    # (upstream) has no BUNDLE DESTINATION on its install(TARGETS ...) call,
    # and nothing sets MACOSX_BUNDLE_INFO_PLIST on the target -- 3.0 dropped
    # native CMake bundling for this target, unlike 2.9.x's PrusaSlicer
    # target. src/CMakeLists.txt still generates a working Info.plist
    # (CFBundleExecutable is "PrusaSlicer", from version.inc's
    # SLIC3R_APP_KEY), it's just never wired to a bundle. Assemble the same
    # Contents/MacOS + Contents/Resources structure here instead, matching
    # what boss's own 2.9.x bundle produced. The bundle must land inside
    # bin/, not at the top level of INSTALL_DIR: prusaslicer-ci's own DMG
    # packaging step (build_macos.yml) hardcodes
    # "${INSTALL_DIR}/bin/PrusaSlicer.app" and does
    # "hdiutil create -srcfolder ${INSTALL_DIR}/bin ..." with an
    # /Applications symlink placed alongside it in that same bin/ directory
    # -- matching 2.9.x's own install(TARGETS ... BUNDLE DESTINATION
    # "${CMAKE_INSTALL_BINDIR}") convention, which put the bundle in bin/
    # too.
    if(BUILD_OS STREQUAL "macos")
        # An earlier run's bundle still owns Contents/Resources, and
        # file(RENAME) refuses to replace a non-empty directory. The install
        # above re-stages everything the bundle holds, so drop it and rebuild
        # it -- otherwise every install after the first one fails.
        file(REMOVE_RECURSE "${INSTALL_DIR}/bin/PrusaSlicer.app")

        set(_bundle_contents "${INSTALL_DIR}/bin/PrusaSlicer.app/Contents")
        file(MAKE_DIRECTORY "${_bundle_contents}/MacOS")
        file(RENAME "${INSTALL_DIR}/bin/slic3r-app-launcher" "${_bundle_contents}/MacOS/PrusaSlicer")
        file(RENAME "${INSTALL_DIR}/resources" "${_bundle_contents}/Resources")
        file(COPY "${BUILD_DIR}/src/Info.plist" DESTINATION "${_bundle_contents}")

        # CFBundleIconFile must resolve directly under Contents/Resources; the
        # renamed resources tree only has it at Resources/icons/PrusaSlicer.icns.
        file(COPY "${_bundle_contents}/Resources/icons/PrusaSlicer.icns" DESTINATION "${_bundle_contents}/Resources")
    endif()

    # Clean up .DS_Store files on macOS
    if(BUILD_OS STREQUAL "macos")
        file(GLOB_RECURSE _ds_store "${INSTALL_DIR}/.DS_Store")
        if(_ds_store)
            file(REMOVE ${_ds_store})
        endif()

        # OCCTWrapper is built STATIC on macOS and linked into libslic3r;
        # the installed .a archive is unused at runtime — drop it from the bundle.
        file(GLOB_RECURSE _occt_a "${INSTALL_DIR}/OCCTWrapper.a")
        if(_occt_a)
            file(REMOVE ${_occt_a})
        endif()
    endif()

    message(STATUS "Installed to: ${INSTALL_DIR}")
endif()
