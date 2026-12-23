cmake_minimum_required(VERSION 3.20)
project(ffx_pc C ASM)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/game/*.c)
list(FILTER GAME_SOURCES EXCLUDE REGEX "\\.inc\\.c$")
add_library(game OBJECT ${GAME_SOURCES})
target_include_directories(game PRIVATE port/include include overlays src)
# The game was written for a 1999 compiler: signed char, wrapping integers and pointer casts between unrelated types.
# No fused multiply-add: every host has to compute the same numbers.
set(GAME_OPTIONS -std=gnu89 -fsigned-char -fwrapv -fno-strict-aliasing -fno-builtin -ffp-contract=off -w -Wno-return-mismatch)
target_compile_options(game PRIVATE ${GAME_OPTIONS})

# Storage and tables of the original data, see docs/DATA.md.
add_library(gamedata OBJECT port/data/ee_data.c port/data/ee_tables.c port/data/ee_symbols.S)
target_include_directories(gamedata PRIVATE port/data port/include include)
target_compile_options(gamedata PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu99 -Wall>)

# The original's sin, cos, atan2 and so on (newlib, fdlibm), in portable C.
file(GLOB LIBM_SOURCES CONFIGURE_DEPENDS port/libm/*.c)
add_library(gamelibm OBJECT ${LIBM_SOURCES})
target_include_directories(gamelibm PRIVATE port/include include)
target_compile_options(gamelibm PRIVATE ${GAME_OPTIONS})

# What the PlayStation 2 did, see docs/PLATFORM.md.
file(GLOB PLATFORM_SOURCES CONFIGURE_DEPENDS port/platform/*.c port/graphics/*.c)
if(WIN32)
  list(FILTER PLATFORM_SOURCES EXCLUDE REGEX "host_posix\\.c$")
else()
  list(FILTER PLATFORM_SOURCES EXCLUDE REGEX "host_windows\\.c$")
endif()
find_package(Threads REQUIRED)
add_executable(ffx ${PLATFORM_SOURCES})
target_include_directories(ffx PRIVATE port/include include)
target_compile_options(ffx PRIVATE -std=gnu11 -fsigned-char -fwrapv -fno-strict-aliasing -ffp-contract=off -Wall -Wextra -Wno-sign-compare -Wno-missing-field-initializers)
target_link_libraries(ffx PRIVATE game gamedata gamelibm Threads::Threads)

# A window, the GPU renderer and controllers. Without SDL 3 there are still the software renderer and runs without a picture.
find_package(SDL3 QUIET CONFIG)
option(FFX_SDL "Window, GPU renderer and input through SDL 3" ${SDL3_FOUND})
if(FFX_SDL)
  find_package(SDL3 REQUIRED CONFIG)
  file(GLOB SDL_SOURCES CONFIGURE_DEPENDS port/sdl/*.c)
  target_sources(ffx PRIVATE ${SDL_SOURCES})
  target_compile_definitions(ffx PRIVATE FFX_SDL)
  target_link_libraries(ffx PRIVATE SDL3::SDL3)
endif()

enable_testing()
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  # Needs the user's disc image in the environment variable FFX_DISC; skipped without it
  add_test(NAME smoke COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/tests/smoke.py $<TARGET_FILE:ffx>)
  set_tests_properties(smoke PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
endif()
