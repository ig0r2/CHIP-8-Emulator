cmake_minimum_required(VERSION 3.24)
project(CHIP8Emulator LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
# SDL3
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.20
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SDL3)
# Project
add_executable(
    chip8
    src/source.cpp
    src/emulator.cpp
    src/display.cpp
    src/frame_buffer.cpp
    src/keyboard.cpp
    src/menu.cpp
    src/beeper.cpp
)
target_link_libraries(chip8 PRIVATE SDL3::SDL3)
# No console window in Release
set_target_properties(chip8 PROPERTIES WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>)
# Copy roms after build
add_custom_command(
    TARGET chip8
    POST_BUILD
    COMMAND
        ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/roms
        $<TARGET_FILE_DIR:chip8>/roms
)
