cmake_minimum_required(VERSION 3.16)

project(wolf4sdl-mlook LANGUAGES CXX)

# Game version to build. Without GAME, the version chosen in version.h is built.
#   -DGAME=wl6   Wolfenstein 3D registered (.WL6)    -> wolf3d
#   -DGAME=wl1   Wolfenstein 3D shareware (.WL1)     -> wolf3d-shareware
#   -DGAME=sod   Spear of Destiny (.SOD, also the mission disks) -> spear
#   -DGAME=sdm   Spear of Destiny demo (.SDM)        -> spear-demo
# Use a separate build folder for each game, e.g. build-sod.
set(GAME "" CACHE STRING "Game version: wl6, wl1, sod or sdm (empty: as chosen in version.h)")
set_property(CACHE GAME PROPERTY STRINGS "" wl6 wl1 sod sdm)

if(GAME STREQUAL "wl6")
    set(GAME_DEFINES CARMACIZED GOODTIMES)
    set(GAME_BINARY wolf3d)
elseif(GAME STREQUAL "wl1")
    set(GAME_DEFINES CARMACIZED UPLOAD)
    set(GAME_BINARY wolf3d-shareware)
elseif(GAME STREQUAL "sod")
    set(GAME_DEFINES CARMACIZED GOODTIMES SPEAR)
    set(GAME_BINARY spear)
elseif(GAME STREQUAL "sdm")
    set(GAME_DEFINES CARMACIZED SPEAR SPEARDEMO)
    set(GAME_BINARY spear-demo)
elseif(GAME STREQUAL "")
    set(GAME_DEFINES "")
    set(GAME_BINARY wolf3d)
else()
    message(FATAL_ERROR "Unknown GAME \"${GAME}\", use one of: wl6 wl1 sod sdm")
endif()

# Name of the executable (default: depends on GAME)
set(WOLF_BINARY "" CACHE STRING "Name of the executable (empty: depends on GAME)")
if(WOLF_BINARY STREQUAL "")
    set(WOLF_BINARY ${GAME_BINARY})
endif()

find_package(SDL3 3.2.0 REQUIRED CONFIG COMPONENTS SDL3)

add_executable(${WOLF_BINARY} WIN32
    fmopl.cpp
    id_ca.cpp
    id_in.cpp
    id_pm.cpp
    id_sd.cpp
    id_us_1.cpp
    id_vh.cpp
    id_vl.cpp
    signon.cpp
    wl_act1.cpp
    wl_act2.cpp
    wl_agent.cpp
    wl_atmos.cpp
    wl_cloudsky.cpp
    wl_debug.cpp
    wl_dir3dspr.cpp
    wl_draw.cpp
    wl_floorceiling.cpp
    wl_game.cpp
    wl_inter.cpp
    wl_main.cpp
    wl_menu.cpp
    wl_parallax.cpp
    wl_play.cpp
    wl_shade.cpp
    wl_state.cpp
    wl_states.cpp
    wl_text.cpp
)

target_link_libraries(${WOLF_BINARY} PRIVATE SDL3::SDL3)

if(GAME_DEFINES)
    target_compile_definitions(${WOLF_BINARY} PRIVATE VERSIONALREADYCHOSEN ${GAME_DEFINES})
endif()

if(MSVC)
    target_compile_definitions(${WOLF_BINARY} PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
    # The game code relies on some old C idioms MSVC warns about a lot
    target_compile_options(${WOLF_BINARY} PRIVATE /W1)
else()
    target_compile_options(${WOLF_BINARY} PRIVATE -Wpointer-arith -Wreturn-type -Wwrite-strings -Wcast-align)
endif()

if(MINGW)
    # Link the C/C++ runtime statically, so only SDL3.dll is needed next to the .exe
    target_link_options(${WOLF_BINARY} PRIVATE -static)
endif()

if(WIN32)
    # Copy SDL3.dll next to the executable, so it can be run from the build folder
    add_custom_command(TARGET ${WOLF_BINARY} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:${WOLF_BINARY}>
        VERBATIM)
endif()

install(TARGETS ${WOLF_BINARY} RUNTIME DESTINATION bin)
