cmake_minimum_required(VERSION 3.21)
project(Pendu LANGUAGES C CXX)

# Application version shown in the main menu (override with -DPENDU_VERSION=x.y.z)
set(PENDU_VERSION "2.0" CACHE STRING "Pendu(view) version string")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# SDL 3 and SDL3_ttf
#  - Linux / macOS: install the development packages (or build them) and let CMake find them,
#    or set CMAKE_PREFIX_PATH to their installation prefix.
#  - Windows (MinGW): when SDL 3 is not installed, the official development SDKs are
#    downloaded by CMake into the build folder.
# ---------------------------------------------------------------------------
find_package(SDL3 CONFIG QUIET)
find_package(SDL3_ttf CONFIG QUIET)

if((NOT SDL3_FOUND OR NOT SDL3_ttf_FOUND) AND WIN32)
    if(NOT MINGW)
        message(FATAL_ERROR "SDL 3 / SDL3_ttf were not found. Use the MinGW toolchain "
                            "(SDKs are then downloaded automatically) or set CMAKE_PREFIX_PATH "
                            "to an SDL 3 and SDL3_ttf installation.")
    endif()
    include(FetchContent)
    if(NOT SDL3_FOUND)
        FetchContent_Declare(SDL3WindowsSDK
            URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-devel-3.4.18-mingw.tar.gz
            URL_HASH SHA256=049b9dd711e3fb3f8d84feb998dfec54a75e17cf539c4a80ff4d058d839771cf
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(SDL3WindowsSDK)
        find_package(SDL3 CONFIG REQUIRED PATHS "${sdl3windowssdk_SOURCE_DIR}/cmake" NO_DEFAULT_PATH)
    endif()
    if(NOT SDL3_ttf_FOUND)
        FetchContent_Declare(SDL3TtfWindowsSDK
            URL https://github.com/libsdl-org/SDL_ttf/releases/download/release-3.2.2/SDL3_ttf-devel-3.2.2-mingw.tar.gz
            URL_HASH SHA256=bb57f26787d6a2e108158562feb061fcdf6f68a110f9c8cf9af42ff343d4e41c
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(SDL3TtfWindowsSDK)
        find_package(SDL3_ttf CONFIG REQUIRED PATHS "${sdl3ttfwindowssdk_SOURCE_DIR}/cmake" NO_DEFAULT_PATH)
    endif()
endif()

find_package(SDL3 3.2 REQUIRED CONFIG)
find_package(SDL3_ttf 3.2 REQUIRED CONFIG)

# Source files in source/
set(SOURCES
    source/main.cpp
    source/game.cpp
    source/game.h
    source/multiplayer.cpp
    source/multiplayer.h
    source/challenges.cpp
    source/challenges.h
    source/scores.cpp
    source/scores.h
    source/trophies.cpp
    source/trophies.h
    source/renderer.cpp
    source/renderer.h
    source/assets.cpp
    source/assets.h
    source/audio.cpp
    source/audio.h
    source/utf8_utils.cpp
    source/utf8_utils.h
    source/version.h
)

# Windows resource icon
if(WIN32)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/source/icone.rc")
        list(APPEND SOURCES source/icone.rc)
    endif()
    # GUI application (no console window); SDL_main.h provides WinMain.
    add_executable(pendu WIN32 ${SOURCES})
else()
    add_executable(pendu ${SOURCES})
endif()

target_compile_definitions(pendu PRIVATE PENDU_VERSION="${PENDU_VERSION}")
target_include_directories(pendu PRIVATE source)
target_link_libraries(pendu PRIVATE SDL3_ttf::SDL3_ttf SDL3::SDL3)

if(MSVC)
    # Sources are UTF-8
    target_compile_options(pendu PRIVATE /utf-8)
    target_compile_definitions(pendu PRIVATE _CRT_SECURE_NO_WARNINGS)
elseif(MINGW)
    target_link_options(pendu PRIVATE -static-libgcc -static-libstdc++)
endif()
if(UNIX AND NOT APPLE)
    target_link_libraries(pendu PRIVATE m)
    # Look for the bundled SDL 3 shared libraries next to the executable (portable Linux package)
    target_link_options(pendu PRIVATE "LINKER:-rpath,\$ORIGIN")
endif()

# Copy assets to build directory
add_custom_command(TARGET pendu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:pendu>/assets"
    COMMENT "Copying assets to build output directory"
)

# On Windows, copy the SDL runtime DLLs next to the executable
if(WIN32)
    add_custom_command(TARGET pendu POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:pendu> "$<TARGET_FILE_DIR:pendu>"
        COMMAND_EXPAND_LISTS
        COMMENT "Copying SDL runtime DLLs"
    )
    if(MINGW)
        # Some MinGW distributions link winpthread dynamically: copy it when present.
        get_filename_component(MINGW_RUNTIME_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        if(EXISTS "${MINGW_RUNTIME_DIR}/libwinpthread-1.dll")
            add_custom_command(TARGET pendu POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${MINGW_RUNTIME_DIR}/libwinpthread-1.dll" "$<TARGET_FILE_DIR:pendu>"
            )
        endif()
    endif()
endif()
