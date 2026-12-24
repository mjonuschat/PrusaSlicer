# Lua for Windows cross builds, where nmake and msvc.mak are not available.
# Installs what msvc.mak installs, without the two executables.
cmake_minimum_required(VERSION 3.13)
project(lua C)

file(GLOB _sources src/*.c)
list(FILTER _sources EXCLUDE REGEX "/(lua|luac)\\.c$")

add_library(lua STATIC ${_sources})
target_compile_definitions(lua PRIVATE LUA_COMPAT_5_3)

install(TARGETS lua ARCHIVE DESTINATION lib)
install(FILES src/lua.h src/luaconf.h src/lualib.h src/lauxlib.h src/lua.hpp DESTINATION include)
