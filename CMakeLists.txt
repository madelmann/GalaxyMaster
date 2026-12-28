cmake_minimum_required(VERSION 3.24)
project(GalaxyMaster VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.10
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SDL3)

add_executable(galaxy-master
    src/main.cpp
    src/core/Game.cpp
    src/core/WorldState.cpp
    src/core/Platform.cpp
    src/core/MatchSetup.cpp
    src/core/WorldRules.cpp
    src/core/Economy.cpp
    src/ai/NeutralAI.cpp
    src/world/Buildings.cpp
    src/world/Technologies.cpp
    src/world/Galaxy.cpp
    src/world/PlanetMap.cpp
    src/world/Placement.cpp
    src/navigation/Movement.cpp
    src/render/Renderer.cpp
    src/render/RendererInterface.cpp
    src/render/RendererStartScreen.cpp
    src/input/Input.cpp
    src/ui/BottomPanel.cpp
    src/ui/StartScreen.cpp
)

target_include_directories(galaxy-master PRIVATE src)
target_link_libraries(galaxy-master PRIVATE SDL3::SDL3)

if(MSVC)
    target_compile_options(galaxy-master PRIVATE /W4 /permissive-)
else()
    target_compile_options(galaxy-master PRIVATE -Wall -Wextra -Wpedantic)
endif()
