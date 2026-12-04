cmake_minimum_required(VERSION 3.16)

project(wolf4sdl-mlook LANGUAGES CXX)

# Name of the executable. The game version (Wolf3D full/shareware, Spear of
# Destiny, ...) is selected in version.h.
set(WOLF_BINARY "wolf3d" CACHE STRING "Name of the executable")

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
