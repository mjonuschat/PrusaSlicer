# Keep the objects that LTO generates while linking the macOS app.
#
# On macOS the debug info stays in the object files, and dsymutil collects it
# after the link. With LTO the linker deletes those objects when it finishes,
# so the dSYM comes out empty. The macOS presets load this file right after
# project(PrusaSlicer).
add_link_options(
    "$<$<STREQUAL:$<TARGET_PROPERTY:NAME>,slic3r-app-launcher>:LINKER:-object_path_lto,${CMAKE_BINARY_DIR}/lto-objects>"
)
