cmake_minimum_required(VERSION 3.20)
project(ffx_pc C ASM)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/game/*.c)
list(FILTER GAME_SOURCES EXCLUDE REGEX "\\.inc\\.c$")
# GNU nested functions, which clang does not support. To be rewritten.
list(FILTER GAME_SOURCES EXCLUDE REGEX "/(ke_2803C0|particle_28FDD8|ppp_289808)\\.c$")

add_library(game OBJECT ${GAME_SOURCES})
target_include_directories(game PRIVATE port/include include overlays src)
# The game was written for a 1999 compiler: signed char, wrapping integers and pointer casts between unrelated types.
target_compile_options(game PRIVATE -std=gnu89 -fsigned-char -fwrapv -fno-strict-aliasing -fno-builtin -w -Wno-return-mismatch)

# Storage and tables of the original data, see docs/DATA.md.
add_library(gamedata OBJECT port/data/ee_data.c port/data/ee_tables.c port/data/ee_symbols.S)
target_include_directories(gamedata PRIVATE port/data port/include include)
target_compile_options(gamedata PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu99 -Wall>)
