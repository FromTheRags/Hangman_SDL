cmake_minimum_required(VERSION 3.16)
project(Pendu LANGUAGES C CXX)

# Application version shown in the main menu (override with -DPENDU_VERSION=x.y.z)
set(PENDU_VERSION "2.0" CACHE STRING "Pendu(view) version string")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
)

# Windows resource icon
if(WIN32)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/source/icone.rc")
        list(APPEND SOURCES source/icone.rc)
    endif()
endif()

# SDL 1.2 & SDL_ttf discovery
if(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(SDL12_ARCH "x64")
    else()
        set(SDL12_ARCH "x86")
    endif()

    # Try system find_package first (e.g. MSYS2 MinGW environment)
    find_package(SDL QUIET)
    find_path(SDL_TTF_INCLUDE_DIR NAMES SDL/SDL_ttf.h SDL_ttf.h PATH_SUFFIXES SDL QUIET)
    find_library(SDL_TTF_LIBRARY NAMES SDL_ttf QUIET)

    # If not found (e.g. CLion bundled MinGW or MSVC), use bundled cmake/sdl12
    if(NOT SDL_FOUND OR NOT SDL_TTF_LIBRARY)
        message(STATUS "Using bundled SDL 1.2 from cmake/sdl12 (${SDL12_ARCH})")
        set(SDL_INCLUDE_DIR
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/include/SDL"
        )
        set(SDL_TTF_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/include/SDL")
        set(SDL_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/lib/${SDL12_ARCH}/SDL.lib")
        set(SDL_TTF_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/lib/${SDL12_ARCH}/SDL_ttf.lib")
        if(MSVC)
            set(SDLMAIN_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/lib/${SDL12_ARCH}/SDLmain.lib")
        else()
            set(SDLMAIN_LIBRARY "")
        endif()
    endif()
else()
    find_package(SDL REQUIRED)

    find_path(SDL_TTF_INCLUDE_DIR
        NAMES SDL/SDL_ttf.h SDL_ttf.h
        PATH_SUFFIXES SDL
    )
    find_library(SDL_TTF_LIBRARY
        NAMES SDL_ttf
    )

    if(NOT SDL_TTF_INCLUDE_DIR OR NOT SDL_TTF_LIBRARY)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/include/SDL/SDL_ttf.h")
            set(SDL_TTF_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/include/SDL")
        endif()
    endif()
endif()

add_executable(pendu ${SOURCES})

target_compile_definitions(pendu PRIVATE PENDU_VERSION="${PENDU_VERSION}")
target_sources(pendu PRIVATE source/version.h)

target_include_directories(pendu PRIVATE
    source
    ${SDL_INCLUDE_DIR}
    ${SDL_TTF_INCLUDE_DIR}
)

if(MSVC)
    target_link_libraries(pendu PRIVATE
        ${SDLMAIN_LIBRARY}
        ${SDL_LIBRARY}
        ${SDL_TTF_LIBRARY}
    )
elseif(WIN32)
    # MinGW on Windows (e.g. CLion bundled MinGW)
    target_link_libraries(pendu PRIVATE
        ${SDL_LIBRARY}
        ${SDL_TTF_LIBRARY}
        mingw32
    )
    if(SDLMAIN_LIBRARY)
        target_link_libraries(pendu PRIVATE ${SDLMAIN_LIBRARY})
    endif()
    if(MINGW)
        target_link_options(pendu PRIVATE -static-libgcc -static-libstdc++)
    endif()
else()
    # Linux / Unix
    target_link_libraries(pendu PRIVATE
        ${SDL_LIBRARY}
        ${SDL_TTF_LIBRARY}
    )
    if(SDLMAIN_LIBRARY)
        target_link_libraries(pendu PRIVATE ${SDLMAIN_LIBRARY})
    endif()
    target_link_libraries(pendu PRIVATE pthread m)
endif()

# Copy assets to build directory
add_custom_command(TARGET pendu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:pendu>/assets"
    COMMENT "Copying assets to build output directory"
)

# On Windows, copy runtime DLLs to build directory and project root
if(WIN32)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/lib/${SDL12_ARCH}")
        file(GLOB RUNTIME_DLLS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sdl12/lib/${SDL12_ARCH}/*.dll")
        foreach(DLL_FILE ${RUNTIME_DLLS})
            add_custom_command(TARGET pendu POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${DLL_FILE}"
                    "$<TARGET_FILE_DIR:pendu>"
                COMMENT "Copying runtime DLL: ${DLL_FILE}"
            )
            add_custom_command(TARGET pendu POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${DLL_FILE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}"
                COMMENT "Copying runtime DLL to root: ${DLL_FILE}"
            )
        endforeach()
    endif()
endif()
