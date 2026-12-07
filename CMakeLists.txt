# CMake build for the zelda3 accessibility fork (Windows, MSVC x64).
#
# Added by the accessibility project; upstream's own build files (Zelda3.sln,
# zelda3.vcxproj, Makefile, run_with_tcc.bat) are left untouched.
# Full instructions: docs/BUILDING.md.
#
#   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
#   cmake --build build --config Release
#
# The exe lands in build/<Config>/. Run it from the repo root or from that
# folder; SwitchDirectory() in src/main.c finds zelda3.ini up to two folders up.

cmake_minimum_required(VERSION 3.24)
project(zelda3_access LANGUAGES C)

if(NOT WIN32 OR NOT MSVC)
  message(FATAL_ERROR "This CMake build currently targets Windows with MSVC only. "
                      "Use upstream's Makefile on other platforms.")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Build x64 only (Prism ships no 32-bit Windows binaries). Pass -A x64.")
endif()

include(FetchContent)

# --- SDL2: official Visual C++ development package -------------------------
FetchContent_Declare(sdl2
  URL      https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-VC.zip
  URL_HASH SHA256=af347939395a58b365846aaea27391e69f9ec9d4dd650d6ac40802159b418a6e
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# --- Prism: prebuilt dynamic package (MPL-2.0) -------------------------------
FetchContent_Declare(prism
  URL      https://github.com/ethindp/prism/releases/download/v0.18.4/prism-windows-x64.zip
  URL_HASH SHA256=623ab4d0efb00d0cd278ed9e6c79c96b60951d285bf2ba8524ce4b718d003520
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

FetchContent_MakeAvailable(sdl2 prism)

set(SDL2_ROOT "${sdl2_SOURCE_DIR}")
add_library(sdl2_vc SHARED IMPORTED)
set_target_properties(sdl2_vc PROPERTIES
  IMPORTED_LOCATION             "${SDL2_ROOT}/lib/x64/SDL2.dll"
  IMPORTED_IMPLIB               "${SDL2_ROOT}/lib/x64/SDL2.lib"
  INTERFACE_INCLUDE_DIRECTORIES "${SDL2_ROOT}/include")

set(PRISM_ROOT "${prism_SOURCE_DIR}")
add_library(prism_dll SHARED IMPORTED)
set_target_properties(prism_dll PROPERTIES
  IMPORTED_LOCATION             "${PRISM_ROOT}/dynamic/release/bin/prism.dll"
  IMPORTED_IMPLIB               "${PRISM_ROOT}/dynamic/release/lib/prism.lib"
  INTERFACE_INCLUDE_DIRECTORIES "${PRISM_ROOT}/include")

# --- Game sources -------------------------------------------------------------
# Same set as upstream's Makefile (src/*.c snes/*.c, gl_core, opus amalgam),
# plus the Windows volume mixer and icon that zelda3.vcxproj uses, plus the
# accessibility mod in src/access/.
file(GLOB ZELDA3_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/src/*.c"
  "${CMAKE_SOURCE_DIR}/snes/*.c"
  "${CMAKE_SOURCE_DIR}/src/access/*.c")
list(APPEND ZELDA3_SOURCES
  "${CMAKE_SOURCE_DIR}/third_party/gl_core/gl_core_3_1.c"
  "${CMAKE_SOURCE_DIR}/third_party/opus-1.3.1-stripped/opus_decoder_amalgam.c"
  "${CMAKE_SOURCE_DIR}/src/platform/win32/volume_control.c"
  "${CMAKE_SOURCE_DIR}/src/platform/win32/zelda3.rc")

add_executable(zelda3 ${ZELDA3_SOURCES})
set_property(TARGET zelda3 PROPERTY C_STANDARD 11)
set_property(TARGET zelda3 PROPERTY C_STANDARD_REQUIRED ON)
# Console subsystem, like upstream: stdout is where the mod's diagnostics go.
set_property(TARGET zelda3 PROPERTY WIN32_EXECUTABLE FALSE)
set_property(TARGET zelda3 PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

target_include_directories(zelda3 PRIVATE "${CMAKE_SOURCE_DIR}")
# Defines and warning settings mirror zelda3.vcxproj (Release|x64).
target_compile_definitions(zelda3 PRIVATE WIN32 _CONSOLE _CRT_SECURE_NO_WARNINGS
                                          $<$<CONFIG:Debug>:_DEBUG> $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
target_compile_options(zelda3 PRIVATE /W3 /wd4244 /wd4018 /wd4996 /utf-8)
target_link_libraries(zelda3 PRIVATE sdl2_vc prism_dll ole32)

# Ship the runtime DLLs and Prism's license files beside the exe.
add_custom_command(TARGET zelda3 POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${SDL2_ROOT}/lib/x64/SDL2.dll"
          "${PRISM_ROOT}/dynamic/release/bin/prism.dll"
          "$<TARGET_FILE_DIR:zelda3>"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PRISM_ROOT}/NOTICE" "$<TARGET_FILE_DIR:zelda3>/prism-NOTICE"
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${PRISM_ROOT}/LICENSES" "$<TARGET_FILE_DIR:zelda3>/prism-LICENSES"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL2_ROOT}/README-SDL.txt" "$<TARGET_FILE_DIR:zelda3>/README-SDL.txt"
  VERBATIM)
