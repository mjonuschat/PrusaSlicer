include(GNUInstallDirs)
set(_cross_args "")
if (MSVC AND NOT CMAKE_HOST_WIN32)
    # SDL's build without the C runtime leaves strlen and wcslen unresolved
    # with clang-cl.
    set(_cross_args -DSDL_LIBC=ON)
endif ()

add_cmake_project(
        SDL
        URL https://github.com/libsdl-org/SDL/releases/download/release-2.32.4/SDL2-2.32.4.zip
        URL_HASH SHA256=030bd2768653bf11cefef06aaa99e61e850326871d283b81d324fb7242b6c702
        CMAKE_ARGS
            -DINCLUDE_INSTALL_DIR=${CMAKE_INSTALL_INCLUDEDIR}
            -DBUILD_SHARED_LIBS=ON
            -DCMAKE_BUILD_SHARED_LIBS=ON
            ${_cross_args}
        EMSCRIPTEN_PORT sdl2
)
