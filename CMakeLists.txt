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

# The effect overlays: spells, attacks of monsters, events. See docs/OVERLAYS.md. Without them the game uses a stand-in.
option(FFX_OVERLAYS "Include the effect overlays (about 3500 small files)" ON)
if(FFX_OVERLAYS)
  add_library(overlays OBJECT port/overlays/overlay_tables.c)
  target_include_directories(overlays PRIVATE port/data port/include include)
  include(port/overlays/units.cmake)
  foreach(unit ${OVERLAY_UNITS})
    string(REPLACE "|" ";" unit "${unit}")
    list(GET unit 0 source)
    list(GET unit 1 folder)
    list(GET unit 2 number)
    list(GET unit 3 prefix)
    set_source_files_properties(${source} PROPERTIES COMPILE_DEFINITIONS
      "FFX_OVERLAY_PREFIX=${prefix};FFX_OVERLAY_UNIT=${number};FFX_OVERLAY_BIND=\"port/overlays/bind/${folder}.h\"")
    list(APPEND OVERLAY_SOURCES ${source})
  endforeach()
  add_library(overlaycode OBJECT ${OVERLAY_SOURCES})
  target_include_directories(overlaycode PRIVATE port/include include src ${CMAKE_SOURCE_DIR})
  target_compile_options(overlaycode PRIVATE ${GAME_OPTIONS} -include overlay_unit.h)
  set(OVERLAY_OBJECTS overlays overlaycode)
endif()

# What the PlayStation 2 did, see docs/PLATFORM.md.
file(GLOB PLATFORM_SOURCES CONFIGURE_DEPENDS port/platform/*.c)
if(WIN32)
  list(FILTER PLATFORM_SOURCES EXCLUDE REGEX "host_posix\\.c$")
else()
  list(FILTER PLATFORM_SOURCES EXCLUDE REGEX "host_windows\\.c$")
endif()
find_package(Threads REQUIRED)
add_executable(ffx ${PLATFORM_SOURCES})
target_include_directories(ffx PRIVATE port/include include)
target_compile_options(ffx PRIVATE -std=gnu11 -fsigned-char -fwrapv -fno-strict-aliasing -ffp-contract=off -Wall -Wextra -Wno-sign-compare -Wno-missing-field-initializers)
target_include_directories(ffx PRIVATE port/data)
target_link_libraries(ffx PRIVATE game gamedata gamelibm ${OVERLAY_OBJECTS} Threads::Threads)
if(FFX_OVERLAYS)
  target_compile_definitions(ffx PRIVATE FFX_OVERLAYS)
endif()

enable_testing()
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  # Needs the user's disc image in the environment variable FFX_DISC; skipped without it
  add_test(NAME smoke COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/tests/smoke.py $<TARGET_FILE:ffx>)
  set_tests_properties(smoke PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
  if(FFX_OVERLAYS)
    add_test(NAME game_over COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/tests/game_over.py $<TARGET_FILE:ffx>)
    add_test(NAME effects COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/tests/effects.py $<TARGET_FILE:ffx> --expect ${CMAKE_SOURCE_DIR}/tests/effects_known.txt)
    set_tests_properties(game_over effects PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 7200)
  endif()
endif()
