# Cross-compile for Windows x64 on a Linux host with clang-cl and lld-link.
#
# Microsoft's C runtime, Windows SDK and ATL are expected at /opt/windows-sdk.
# The environment variables INCLUDE and LIB point clang-cl and lld-link at them,
# so they also reach builds that replace CMake's flags.

include("${CMAKE_CURRENT_LIST_DIR}/../toolchain-msvc-ninja.cmake")

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)

set(CMAKE_C_COMPILER clang-cl)
set(CMAKE_CXX_COMPILER clang-cl)
set(CMAKE_C_COMPILER_TARGET x86_64-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-windows-msvc)
set(CMAKE_LINKER lld-link)
set(CMAKE_AR llvm-lib)
set(CMAKE_RC_COMPILER llvm-rc)
set(CMAKE_MT llvm-mt)
set(CMAKE_ASM_MASM_COMPILER llvm-ml)
set(CMAKE_ASM_MASM_FLAGS_INIT "-m64")

# The SDK is fetched without the debug C runtime, so CMake's compiler checks
# cannot use their default Debug configuration.
set(CMAKE_TRY_COMPILE_CONFIGURATION Release)

set(_sdk /opt/windows-sdk)
# llvm-rc does not read INCLUDE. Resource files use characters of code page
# 1252, which it has to be told.
set(CMAKE_RC_FLAGS_INIT "/C 1252 /I ${_sdk}/sdk/include/um /I ${_sdk}/sdk/include/shared /I ${_sdk}/sdk/include/ucrt /I ${_sdk}/crt/include")

# cmake/modules/WinSDK.cmake looks for the WinRT headers here.
set(WIN10SDK_PATH "${_sdk}/sdk" CACHE PATH "Windows SDK root")
set(SLIC3R_PCH OFF CACHE BOOL "Precompiled headers are not supported with MSVC")

# Static OpenSSL libraries that deps/+OpenSSL installs instead of building.
set(BOSS_PREBUILT_OPENSSL /opt/openssl-win64 CACHE PATH "Prebuilt OpenSSL")

# cl.exe compiles C++ exceptions and these intrinsics without further flags;
# clang-cl needs both named. SSE4.1 is the CPU baseline of this build.
add_compile_options(
    "$<$<COMPILE_LANGUAGE:CXX>:/EHsc>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:/clang:-msse4.1>"
)
# SDL_endian.h defines _m_prefetch itself unless this guard of clang's header
# is set, and then the two definitions collide.
add_compile_definitions(__PRFCHWINTRIN_H)

# Noise on every file: flags meant for another compiler driver (/MP,
# -fsigned-char; char is signed on x86_64 anyway) and include names whose case
# differs from the file, which fetch-sdk.sh covers where it matters.
add_compile_options(
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wno-unused-command-line-argument>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wno-unknown-argument>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:/clang:-Wno-nonportable-include-path>"
)

# Set by build.cmake for the dependencies, whose own warning flags amount to
# /Wall, which clang-cl reads as every warning there is.
if(DEFINED ENV{BOSS_CROSS_QUIET})
    add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/clang:-w>")
endif()

# ThinLTO: bound the threads per link and keep generated objects on disk.
add_link_options("/opt:lldltojobs=4" "/lldltocache:${CMAKE_BINARY_DIR}/lto-cache")

set(CMAKE_FIND_ROOT_PATH "${_sdk}" ${CMAKE_PREFIX_PATH})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

unset(_sdk)
