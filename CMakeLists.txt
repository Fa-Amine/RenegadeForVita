# Renegade for Vita: build for Linux (debug builds) and the PS Vita.
#
# Linux:  cmake -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j
# Vita:   cmake -B build-vita -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
#         cmake --build build-vita -j        (makes Renegade.vpk; see docs/VITA.md)
#
# The original Visual C++ 6 workspace (Code/commando.dsw) is left untouched.
# Game data is never part of this repository; the game reads it from the
# player's own copy at run time.

cmake_minimum_required(VERSION 3.16)
project(RenegadeForVita LANGUAGES C CXX)

# The VitaSDK toolchain file sets VITA.
if(VITA OR CMAKE_C_COMPILER MATCHES "arm-vita-eabi")
    set(RENEGADE_VITA ON)
    include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
    message(STATUS "Target: PS Vita")
    # Debug info in the ELF only (the installed eboot.bin leaves it out), so
    # a Vita crash dump can be turned into file and line numbers.
    add_compile_options(-g)
    # Keep the game's own progress messages in the log file (no debug checks).
    add_compile_definitions(WW_ALWAYS_LOG)
else()
    set(RENEGADE_VITA OFF)
endif()

option(RENEGADE_LINUX_32BIT "Build 32-bit on Linux (the engine assumes 32-bit pointers)" ON)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND RENEGADE_LINUX_32BIT)
    add_compile_options(-m32)
    add_link_options(-m32)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# The code base is pre-standard C++ (Visual C++ 6). gnu++98 plus -fpermissive
# accepts most of it; the rest is fixed in the sources. -fshort-wchar keeps
# wchar_t 16-bit, as on Windows, so strings match the game's data files.
set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_EXTENSIONS ON)
add_compile_options(
    -fshort-wchar
    -fno-strict-aliasing
    $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>
    -Wno-narrowing
    -w
)
add_compile_definitions(
    _UNIX
    # 32-bit builds need 64-bit stat/readdir: Windows drives under WSL (/mnt/c)
    # and some Linux filesystems hand out inode numbers that do not fit in
    # 32 bits, and the old calls then fail with EOVERFLOW.
    _FILE_OFFSET_BITS=64
    WW_NO_ONLINE_SERVICES   # Westwood Online and GameSpy are gone; LAN and direct IP only
    STDC_HEADERS
    REGEX_MALLOC
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Debug>:WWDEBUG>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
)

set(CODE ${CMAKE_SOURCE_DIR}/Code)
include(cmake/Sources.cmake)

# Platform layer: Win32 replacements for Linux and the Vita.
# The commit being built, shown in the Vita log so each test names its build.
execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
                OUTPUT_VARIABLE WW_GIT_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT WW_GIT_COMMIT)
    set(WW_GIT_COMMIT "unknown")
endif()
set_source_files_properties(${CODE}/Platform/src/ww_port_options.cpp PROPERTIES
    COMPILE_DEFINITIONS "WW_BUILD_ID=\"${WW_GIT_COMMIT}\"")

add_library(platform STATIC
    Code/Platform/src/platform.cpp
    Code/Platform/src/handles.cpp
    Code/Platform/src/resources.cpp
    Code/Platform/src/wwfont_stb.cpp
    Code/Platform/src/mss_mixer.cpp
    Code/Platform/src/audio_null.cpp
    Code/Platform/src/d3d8_device.cpp
    Code/Platform/src/d3dx8.cpp
    Code/Platform/src/ww_input.cpp
    Code/Platform/src/ww_gamepad.cpp
    Code/Platform/src/ww_keymap.cpp
    Code/Platform/src/ww_controls.cpp
    Code/Platform/src/ww_port_options.cpp
    Code/Platform/src/wwwchar.cpp
    Code/Platform/src/registry_ini.cpp
)
target_include_directories(platform PUBLIC
    ${CODE}/Platform/include
    ${CODE}/wwdebug
    ${CODE}/wwlib
)
find_package(Threads REQUIRED)
target_link_libraries(platform PUBLIC Threads::Threads)

# Game window: SDL2 (32-bit). Ubuntu 24.04 cannot install libsdl2-dev:i386
# next to 64-bit packages, so docs/BUILDING.md unpacks its headers into a
# folder instead; point SDL2_ROOT at it (default /opt/sdl2-i386/usr).
# Without SDL the game builds with no window (Platform/src/window_null.cpp).
set(SDL2_ROOT "/opt/sdl2-i386/usr" CACHE PATH "Folder holding include/SDL2 for 32-bit SDL2")
option(RENEGADE_USE_SDL "Open a window with SDL2 when it is found" ON)
if(RENEGADE_USE_SDL AND NOT RENEGADE_VITA)
    find_path(SDL2_INCLUDE_DIR SDL.h
        HINTS ${SDL2_ROOT}/include/SDL2 /usr/include/SDL2
        NO_DEFAULT_PATH)
    find_path(SDL2_ARCH_INCLUDE_DIR SDL2/_real_SDL_config.h
        HINTS ${SDL2_ROOT}/include/i386-linux-gnu /usr/include/i386-linux-gnu
        NO_DEFAULT_PATH)
    find_library(SDL2_LIBRARY NAMES libSDL2-2.0.so.0 SDL2-2.0 SDL2
        HINTS /usr/lib/i386-linux-gnu ${SDL2_ROOT}/lib/i386-linux-gnu
        NO_DEFAULT_PATH)
endif()
if(RENEGADE_VITA)
    # Vita: the screen through vitaGL, the Vita's own controls and audio.
    message(STATUS "Game window: Vita screen (vitaGL)")
    target_sources(platform PRIVATE
        Code/Platform/src/vita_window.cpp
        Code/Platform/src/audio_vita.cpp
        Code/Platform/src/d3d8_gl.cpp)
elseif(RENEGADE_USE_SDL AND SDL2_INCLUDE_DIR AND SDL2_LIBRARY)
    message(STATUS "Game window: SDL2 (${SDL2_LIBRARY})")
    target_sources(platform PRIVATE Code/Platform/src/sdl_window.cpp Code/Platform/src/audio_sdl.cpp)
    # Drawing: OpenGL 1.x fixed function (32-bit libGL from libgl1:i386).
    find_library(GL_LIBRARY NAMES libGL.so.1 GL HINTS /usr/lib/i386-linux-gnu NO_DEFAULT_PATH)
    if(GL_LIBRARY)
        message(STATUS "Drawing: OpenGL (${GL_LIBRARY})")
        target_sources(platform PRIVATE Code/Platform/src/d3d8_gl.cpp)
        target_link_libraries(platform PUBLIC ${GL_LIBRARY})
    else()
        message(STATUS "Drawing: none (32-bit libGL not found; install libgl1:i386)")
        target_sources(platform PRIVATE Code/Platform/src/d3d8_gl_null.cpp)
    endif()
    target_include_directories(platform PRIVATE ${SDL2_INCLUDE_DIR})
    if(SDL2_ARCH_INCLUDE_DIR)
        target_include_directories(platform PRIVATE ${SDL2_ARCH_INCLUDE_DIR})
    endif()
    target_link_libraries(platform PUBLIC ${SDL2_LIBRARY})
else()
    message(STATUS "Game window: none (SDL2 32-bit not found; see docs/BUILDING.md)")
    target_sources(platform PRIVATE Code/Platform/src/window_null.cpp Code/Platform/src/audio_out_null.cpp)
    target_sources(platform PRIVATE Code/Platform/src/d3d8_gl_null.cpp)
endif()

add_library(wwdebug STATIC ${WWDEBUG_SOURCES})
target_include_directories(wwdebug PUBLIC ${CODE}/wwdebug)
target_link_libraries(wwdebug PUBLIC platform)

add_library(wwlib STATIC ${WWLIB_SOURCES})
target_include_directories(wwlib PUBLIC ${CODE}/wwlib)
target_link_libraries(wwlib PUBLIC wwdebug platform)
# wwdebug's memory log uses wwlib's allocator, so the two depend on each other.
target_link_libraries(wwdebug PUBLIC wwlib)

# wwmath and wwsaveload depend on each other (curves are saveable objects).
add_library(wwmath STATIC ${WWMATH_SOURCES})
target_include_directories(wwmath PUBLIC ${CODE}/WWMath ${CODE}/wwsaveload)
target_link_libraries(wwmath PUBLIC wwlib)

add_library(wwsaveload STATIC ${WWSAVELOAD_SOURCES})
target_include_directories(wwsaveload PUBLIC ${CODE}/wwsaveload ${CODE}/WWMath)
target_link_libraries(wwsaveload PUBLIC wwlib)
target_link_libraries(wwmath PUBLIC wwsaveload)

add_library(wwbitpack STATIC ${WWBITPACK_SOURCES})
target_include_directories(wwbitpack PUBLIC ${CODE}/wwbitpack)
target_link_libraries(wwbitpack PUBLIC wwlib)

add_library(wwutil STATIC ${WWUTIL_SOURCES} Code/Platform/src/stubs.cpp)
target_include_directories(wwutil PUBLIC ${CODE}/wwutil)
target_link_libraries(wwutil PUBLIC wwmath wwlib)
# wwbitpack's encoders use wwutil helpers.
target_link_libraries(wwbitpack PUBLIC wwutil)

add_library(wwtranslatedb STATIC ${WWTRANSLATEDB_SOURCES})
target_include_directories(wwtranslatedb PUBLIC ${CODE}/wwtranslatedb)
target_link_libraries(wwtranslatedb PUBLIC wwsaveload wwlib)

add_library(wwnet STATIC ${WWNET_SOURCES})
target_include_directories(wwnet PUBLIC ${CODE}/wwnet ${CODE})
target_link_libraries(wwnet PUBLIC wwbitpack wwutil wwmath wwlib)

# Engine: rendering, physics, sound and the menu framework.
# ww3d2 talks to Direct3D 8; Code/Platform supplies the D3D8 interfaces.
add_library(ww3d2 STATIC ${WW3D2_SOURCES})
target_include_directories(ww3d2 PUBLIC ${CODE}/ww3d2 ${CODE}/WWAudio)
target_link_libraries(ww3d2 PUBLIC wwsaveload wwmath wwlib)

add_library(wwaudio STATIC ${WWAUDIO_SOURCES})
target_include_directories(wwaudio PUBLIC ${CODE}/WWAudio)
target_link_libraries(wwaudio PUBLIC ww3d2 wwsaveload wwmath wwlib)

add_library(wwphys STATIC ${WWPHYS_SOURCES})
target_include_directories(wwphys PUBLIC ${CODE}/wwphys)
target_link_libraries(wwphys PUBLIC ww3d2 wwbitpack wwsaveload wwmath wwlib)

add_library(wwui STATIC ${WWUI_SOURCES})
target_include_directories(wwui PUBLIC ${CODE}/wwui)
target_link_libraries(wwui PUBLIC ww3d2 wwaudio wwtranslatedb wwlib)

# Game logic: soldiers, vehicles, weapons, AI, HUD, saving and loading.
add_library(combat STATIC ${COMBAT_SOURCES})
target_include_directories(combat PUBLIC ${CODE}/Combat ${CODE}/Commando)
target_link_libraries(combat PUBLIC wwphys wwui wwaudio ww3d2 wwnet wwtranslatedb wwbitpack wwutil wwsaveload wwmath wwlib)

# Mission scripts. On Windows these were scripts.dll; here they are linked
# into the game and register themselves (Scripts/DLLmain.cpp). Scripts keeps
# its own copies of a few wwlib headers, so its folder comes first.
add_library(scripts STATIC ${SCRIPTS_SOURCES})
target_include_directories(scripts BEFORE PRIVATE ${CODE}/Scripts)
target_link_libraries(scripts PUBLIC wwmath wwlib platform)

# Westwood Online client. Kept so the menus that mention it still build; its
# COM objects can never be created here, so it stays switched off.
add_library(wwonline STATIC ${WWONLINE_SOURCES})
target_include_directories(wwonline PUBLIC ${CODE}/WWOnline ${CODE}/wolapi ${CODE} PRIVATE ${CODE}/Commando ${CODE}/Combat)
target_link_libraries(wwonline PUBLIC combat wwui wwlib platform)

# Cutscene subtitles; the movie player itself is a stand-in (no Bink SDK).
add_library(binkmovie STATIC ${BINKMOVIE_SOURCES})
target_include_directories(binkmovie PUBLIC ${CODE}/BinkMovie PRIVATE ${CODE})
target_link_libraries(binkmovie PUBLIC ww3d2 wwlib)

# Remote control for dedicated servers.
add_library(scontrol STATIC ${SCONTROL_SOURCES})
target_include_directories(scontrol PUBLIC ${CODE}/SControl)
target_link_libraries(scontrol PUBLIC wwnet wwlib)

# Menus are Win32 dialog templates in Commando/chat.rc. There is no resource
# compiler here, so a script turns them into C++ data at build time; the
# game registers them at start-up (ww_register_dialog_resources).
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(RC_DIALOGS_CPP ${CMAKE_CURRENT_BINARY_DIR}/generated/rc_dialogs.cpp)
add_custom_command(
    OUTPUT ${RC_DIALOGS_CPP}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/generated
    COMMAND Python3::Interpreter ${CODE}/Platform/scripts/rc_dialogs.py
            ${CODE}/Commando/chat.rc,${CODE}/Commando/port_dialogs.rc ${RC_DIALOGS_CPP}
            ${CODE}/Commando/resource.h ${CODE}/Commando/dialogresource.h ${CODE}/Commando/port_resource.h
    DEPENDS ${CODE}/Platform/scripts/rc_dialogs.py ${CODE}/Commando/chat.rc ${CODE}/Commando/port_dialogs.rc
            ${CODE}/Commando/resource.h ${CODE}/Commando/dialogresource.h ${CODE}/Commando/port_resource.h
    COMMENT "Converting menu dialogs from chat.rc")

# The game itself: startup, menus, network game modes, console.
add_library(commando STATIC ${COMMANDO_SOURCES} ${RC_DIALOGS_CPP})
target_include_directories(commando PUBLIC ${CODE}/Commando ${CODE} ${CODE}/BandTest)
target_link_libraries(commando PUBLIC combat scripts wwonline binkmovie scontrol wwphys wwui wwaudio ww3d2 wwnet wwtranslatedb wwbitpack wwutil wwsaveload wwmath wwlib wwdebug platform)

# The game program. Run it with --data pointing at your own Renegade install.
# Many game classes register themselves from static objects (save/load
# factories, definition factories, mission scripts) that nothing calls by
# name. A plain static link would drop them, so every library is linked whole.
add_executable(renegade ${CODE}/Commando/port_main.cpp)
target_link_libraries(renegade PRIVATE
    -Wl,--whole-archive
    commando wwonline combat scripts binkmovie scontrol wwphys wwui wwaudio ww3d2
    wwnet wwtranslatedb wwbitpack wwutil wwsaveload wwmath wwlib wwdebug platform
    -Wl,--no-whole-archive
    pthread)

if(RENEGADE_VITA)
    # vitaGL and the Vita system libraries it and the platform layer use.
    target_link_libraries(renegade PRIVATE
        vitaGL vitashark SceShaccCgExt mathneon taihen_stub
        SceShaccCg_stub SceKernelDmacMgr_stub SceGxm_stub SceDisplay_stub
        SceCtrl_stub SceTouch_stub SceMotion_stub SceAudio_stub ScePower_stub
        SceAppMgr_stub SceAppUtil_stub SceCommonDialog_stub SceSysmodule_stub
        SceNet_stub SceNetCtl_stub SceLibKernel_stub SceIofilemgr_stub
        stdc++ m c)
    set(VITA_TITLEID "RFVP00001")
    set(VITA_VERSION "00.01")
    # UNSAFE: the game reads ux0:data/renegade/, outside its own folder.
    vita_create_self(eboot.bin renegade UNSAFE)
    # ATTRIBUTE2=12 raises the app's main memory from 256 MB to 365 MB. The
    # game heap alone is 256 MB (port_main.cpp), so without it the program,
    # its stacks and vitaGL do not fit and the game dies at start-up.
    set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d ATTRIBUTE2=12")
    vita_create_vpk(Renegade.vpk ${VITA_TITLEID} eboot.bin
        VERSION ${VITA_VERSION}
        NAME "Renegade (Vita port)"
        FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/icon0.png sce_sys/icon0.png
        FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
        FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
        FILE ${CMAKE_SOURCE_DIR}/vita/sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml)
    return()   # the tests below are for the PC build
endif()

# Smoke test for the platform layer and core libraries.
enable_testing()
add_executable(core_smoke_test tests/core_smoke_test.cpp)
target_link_libraries(core_smoke_test PRIVATE wwmath wwsaveload wwlib wwdebug platform)
add_test(NAME core_smoke_test COMMAND core_smoke_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# Starts the 3D engine on the stand-in Direct3D 8 with no window or game data.
add_executable(engine_link_test tests/engine_link_test.cpp)
target_link_libraries(engine_link_test PRIVATE wwphys wwui wwaudio ww3d2 wwtranslatedb wwsaveload wwmath wwlib wwdebug platform)
add_test(NAME engine_link_test COMMAND engine_link_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# The game program starts, finds every mission script, and explains what to do
# when no game data is present (the repository never contains game data).
add_test(NAME renegade_version COMMAND renegade --version)
set_tests_properties(renegade_version PROPERTIES PASS_REGULAR_EXPRESSION "[1-9][0-9]* mission scripts linked")
add_test(NAME renegade_no_data COMMAND renegade --data ${CMAKE_CURRENT_BINARY_DIR}/no-such-folder)
set_tests_properties(renegade_no_data PROPERTIES PASS_REGULAR_EXPRESSION "no game data found")

# The menu dialogs converted from chat.rc can be found and read back.
add_executable(menu_resources_test tests/menu_resources_test.cpp ${RC_DIALOGS_CPP})
target_include_directories(menu_resources_test PRIVATE ${CODE}/Commando)
target_link_libraries(menu_resources_test PRIVATE platform)
add_test(NAME menu_resources_test COMMAND menu_resources_test)
set_tests_properties(renegade_version PROPERTIES PASS_REGULAR_EXPRESSION "[1-9][0-9]* mission scripts linked, [1-9][0-9]* menu dialogs")

# Menu text: the TrueType font backend finds a font for "Arial MT" and draws
# letters into the picture the engine copies into textures.
add_executable(font_render_test tests/font_render_test.cpp)
target_link_libraries(font_render_test PRIVATE platform)
add_test(NAME font_render_test COMMAND font_render_test)

# Sound: the Miles stand-in decodes and mixes test sounds (no sound card needed).
add_executable(audio_mixer_test tests/audio_mixer_test.cpp)
target_link_libraries(audio_mixer_test PRIVATE platform)
add_test(NAME audio_mixer_test COMMAND audio_mixer_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# Twin-stick gamepad: stick and button states become the keys and mouse
# movements the game's bindings use.
add_executable(gamepad_test tests/gamepad_test.cpp)
target_link_libraries(gamepad_test PRIVATE platform)
add_test(NAME gamepad_test COMMAND gamepad_test)
add_executable(menu_input_test tests/menu_input_test.cpp)
target_link_libraries(menu_input_test PRIVATE platform)
add_test(NAME menu_input_test COMMAND menu_input_test)

# Window and input (only when SDL was found): fake key, mouse and close events
# reach the game's input queue as DirectInput codes.
if(RENEGADE_USE_SDL AND SDL2_INCLUDE_DIR AND SDL2_LIBRARY)
    add_executable(window_input_test tests/window_input_test.cpp)
    target_include_directories(window_input_test PRIVATE ${SDL2_INCLUDE_DIR})
    if(SDL2_ARCH_INCLUDE_DIR)
        target_include_directories(window_input_test PRIVATE ${SDL2_ARCH_INCLUDE_DIR})
    endif()
    target_link_libraries(window_input_test PRIVATE platform)
    add_test(NAME window_input_test COMMAND window_input_test)
endif()

# Start-up: the game runs its main loop for a few seconds on a virtual screen
# with a placeholder data folder (an empty always.dat made here, not game
# data). It fails on any crash; missing strings and models only log asserts.
if(RENEGADE_USE_SDL AND SDL2_INCLUDE_DIR AND SDL2_LIBRARY AND GL_LIBRARY)
    find_program(XVFB_RUN_STARTUP xvfb-run)
    if(XVFB_RUN_STARTUP)
        file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/startup-test-data/data)
        file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/startup-test-data/data/always.dat)
        add_test(NAME renegade_startup
            COMMAND ${XVFB_RUN_STARTUP} -a -s "-screen 0 1024x768x24"
                $<TARGET_FILE:renegade> --data ${CMAKE_CURRENT_BINARY_DIR}/startup-test-data --quit-after 8)
        set_tests_properties(renegade_startup PROPERTIES ENVIRONMENT "RENEGADE_AUDIO=off" TIMEOUT 60)
    endif()
endif()

# Drawing through OpenGL (only when SDL and libGL were found): renders a few
# shapes with the Direct3D 8 calls the engine uses and checks the pixels.
# Uses a virtual screen (xvfb-run) when available, otherwise the desktop.
if(RENEGADE_USE_SDL AND SDL2_INCLUDE_DIR AND SDL2_LIBRARY AND GL_LIBRARY)
    add_executable(gl_draw_test tests/gl_draw_test.cpp)
    target_link_libraries(gl_draw_test PRIVATE platform)
    find_program(XVFB_RUN xvfb-run)
    if(XVFB_RUN)
        add_test(NAME gl_draw_test COMMAND ${XVFB_RUN} -a -s "-screen 0 640x480x24" $<TARGET_FILE:gl_draw_test>)
    else()
        add_test(NAME gl_draw_test COMMAND gl_draw_test)
    endif()
endif()
