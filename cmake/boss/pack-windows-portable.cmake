# Pack a cross-compiled Windows build as a portable zip.
#
# Usage: cmake -DBUILD_DIR=build -DOUTPUT=<zip> -P cmake/boss/pack-windows-portable.cmake
#
# The zip holds one folder, PrusaSlicer, with PrusaSlicer.exe (the launcher,
# renamed as native CI does when packaging), the DLLs beside it and a copy of the resources. It holds no Visual C++ runtime.
cmake_minimum_required(VERSION 3.21)

if(NOT BUILD_DIR OR NOT OUTPUT)
    message(FATAL_ERROR "Set -DBUILD_DIR=<dir> and -DOUTPUT=<zip>")
endif()

get_filename_component(_source "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
get_filename_component(_build "${BUILD_DIR}" ABSOLUTE)
get_filename_component(_output "${OUTPUT}" ABSOLUTE)
set(_bin "${_build}/src/slic3r-app-launcher")
set(_stage "${_build}/portable")

foreach(_required "${_bin}/slic3r-app-launcher.exe" "${_source}/resources/icons")
    if(NOT EXISTS "${_required}")
        message(FATAL_ERROR "Missing: ${_required}")
    endif()
endforeach()

file(REMOVE_RECURSE "${_stage}")
file(REMOVE "${_output}")
file(GLOB _binaries "${_bin}/*.dll")
file(COPY ${_binaries} DESTINATION "${_stage}/PrusaSlicer")
file(COPY_FILE "${_bin}/slic3r-app-launcher.exe" "${_stage}/PrusaSlicer/PrusaSlicer.exe")
file(COPY "${_source}/resources" DESTINATION "${_stage}/PrusaSlicer")

execute_process(
    COMMAND ${CMAKE_COMMAND} -E tar cf "${_output}" --format=zip PrusaSlicer
    WORKING_DIRECTORY "${_stage}"
    RESULT_VARIABLE _result
)
if(NOT _result EQUAL 0)
    message(FATAL_ERROR "Packing failed: ${_result}")
endif()
file(REMOVE_RECURSE "${_stage}")
message(STATUS "Packed: ${_output}")
