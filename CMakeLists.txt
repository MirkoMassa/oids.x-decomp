cmake_minimum_required(VERSION 3.16)
project(oids_port C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(EMSCRIPTEN)
    # Browser build: SDL2 comes from Emscripten's ports, legacy OpenGL is
    # emulated on WebGL. The page lets the player pick their own OIDS.X folder;
    # -DOIDS_PRELOAD=/path/to/OIDS.X instead packages it (personal use only).
    set(OIDS_PRELOAD "" CACHE PATH "OIDS.X folder to package into the web build (private use only)")
else()
    find_package(SDL2 REQUIRED CONFIG)
    find_package(OpenGL REQUIRED)
endif()

add_executable(oids
    src/main.c
    src/app.c
    src/orig.c
    src/datafile.c
    src/rsrc.c
    src/sprites.c
    src/gfx.c
    src/sound.c
    src/galaxy.c
    src/terrain.c
    src/bases.c
    src/game.c
    src/weapons.c
    src/lib.c
    src/objects.c
    src/mship.c
    src/hud.c
    src/exhaust.c
)

if(EMSCRIPTEN)
    set_target_properties(oids PROPERTIES SUFFIX ".html")
    target_compile_options(oids PRIVATE -sUSE_SDL=2)
    target_link_options(oids PRIVATE
        -sUSE_SDL=2 -sLEGACY_GL_EMULATION=1 -sALLOW_MEMORY_GROWTH=1
        -sFORCE_FILESYSTEM=1 -sINVOKE_RUN=0 -sEXIT_RUNTIME=0
        "-sEXPORTED_RUNTIME_METHODS=['callMain','FS']"
        --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html)
    if(OIDS_PRELOAD)
        target_link_options(oids PRIVATE --preload-file "${OIDS_PRELOAD}@/data")
    endif()
else()
    if(TARGET SDL2::SDL2main)
        target_link_libraries(oids PRIVATE SDL2::SDL2main)
    endif()
    # OIDS_STATIC_SDL=ON links a static SDL2 (self-contained macOS app).
    option(OIDS_STATIC_SDL "Link SDL2 statically" OFF)
    if(OIDS_STATIC_SDL)
        target_link_libraries(oids PRIVATE SDL2::SDL2-static OpenGL::GL)
    else()
        target_link_libraries(oids PRIVATE SDL2::SDL2 OpenGL::GL)
    endif()
endif()

if(APPLE)
    target_compile_definitions(oids PRIVATE GL_SILENCE_DEPRECATION)
    # Double-clickable app; put oids.app in (or next to) the OIDS.X folder.
    set_target_properties(oids PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "OIDS.X Port"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.oids-port.oids"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "10.0.4-port"
        MACOSX_BUNDLE_INFO_STRING "Native port of OIDS.X 10.0.4")
endif()
if(MSVC)
    target_compile_definitions(oids PRIVATE _CRT_SECURE_NO_WARNINGS)
    set_target_properties(oids PROPERTIES WIN32_EXECUTABLE TRUE)
else()
    target_compile_options(oids PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
if(WIN32 AND NOT MSVC)
    # MinGW: no runtime DLLs needed besides SDL2.dll.
    target_link_options(oids PRIVATE -static-libgcc -mwindows)
endif()
if(WIN32 AND NOT EMSCRIPTEN)
    # Ship SDL2.dll next to oids.exe.
    add_custom_command(TARGET oids POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:oids>)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(oids PRIVATE m)
endif()
