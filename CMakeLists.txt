cmake_minimum_required(VERSION 3.24)
project(GalaxyMaster VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Programs and, on Windows, SDL's DLL end up in the same folder.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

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

# Everything that works without a window. It does not link SDL, so the rules cannot
# come to depend on it, and the tests can use it directly.
add_library(galaxy-logic STATIC
    src/core/WorldState.cpp
    src/core/MatchSetup.cpp
    src/core/MatchSave.cpp
    src/core/SaveFolder.cpp
    src/core/Settings.cpp
    src/core/WorldRules.cpp
    src/core/Diplomacy.cpp
    src/core/Economy.cpp
    src/core/Trade.cpp
    src/ai/NeutralAI.cpp
    src/audio/BattleSounds.cpp
    src/audio/MatchMood.cpp
    src/audio/Mixer.cpp
    src/audio/MusicDirector.cpp
    src/audio/ShipVoices.cpp
    src/audio/SoundFile.cpp
    src/audio/SoundLibrary.cpp
    src/world/Buildings.cpp
    src/world/Technologies.cpp
    src/world/Exploration.cpp
    src/world/Galaxy.cpp
    src/world/PlanetGenerator.cpp
    src/world/PlanetMap.cpp
    src/world/Ships.cpp
    src/world/SpecialSites.cpp
    src/world/Placement.cpp
    src/navigation/Movement.cpp
    src/input/Input.cpp
    src/input/Key.cpp
    src/input/KeyBindings.cpp
    src/render/BuildingLights.cpp
    src/render/EngineTrail.cpp
    src/render/Explosions.cpp
    src/render/Landscape.cpp
    src/render/LandscapeQueue.cpp
    src/render/LiquidMotion.cpp
    src/render/MountainSheet.cpp
    src/render/PictureMask.cpp
    src/render/RuinPicture.cpp
    src/render/ShipHeading.cpp
    src/render/ShipGroups.cpp
    src/render/Smoke.cpp
    src/ui/BottomPanel.cpp
    src/ui/BuildMenu.cpp
    src/ui/OptionsScreen.cpp
    src/ui/ResultScreen.cpp
    src/ui/SaveScreen.cpp
    src/ui/StartScreen.cpp
    src/ui/DiplomacyWindow.cpp
    src/ui/NoticeLog.cpp
    src/ui/QuickSelection.cpp
    src/ui/Text.cpp
    src/ui/TradeWindow.cpp
    src/ui/ViewLimits.cpp
)
target_include_directories(galaxy-logic PUBLIC src)
target_include_directories(galaxy-logic SYSTEM PRIVATE third_party/stb)
find_package(Threads REQUIRED)
target_link_libraries(galaxy-logic PUBLIC Threads::Threads)

add_executable(galaxy-master
    src/main.cpp
    src/audio/AudioPlayer.cpp
    src/core/Game.cpp
    src/core/Platform.cpp
    src/render/Font.cpp
    src/render/Renderer.cpp
    src/render/RendererExplosions.cpp
    src/render/RendererInterface.cpp
    src/render/RendererOptionsScreen.cpp
    src/render/RendererSaveScreen.cpp
    src/render/RendererStartScreen.cpp
)
target_link_libraries(galaxy-master PRIVATE galaxy-logic SDL3::SDL3)
target_include_directories(galaxy-master SYSTEM PRIVATE third_party/stb)

# Run them with: ctest --test-dir build --output-on-failure
enable_testing()
add_executable(galaxy-tests
    tests/main.cpp
    tests/TestMatch.cpp
    tests/TestRunner.cpp
    tests/AITests.cpp
    tests/AudioTests.cpp
    tests/ColonizationTests.cpp
    tests/ConquestTests.cpp
    tests/ConstructionTests.cpp
    tests/DiplomacyTests.cpp
    tests/EconomyTests.cpp
    tests/InputTests.cpp
    tests/LandscapeTests.cpp
    tests/MatchSetupTests.cpp
    tests/OptionsTests.cpp
    tests/OutcomeTests.cpp
    tests/RepairTests.cpp
    tests/ResearchTests.cpp
    tests/SaveTests.cpp
    tests/ShipTests.cpp
    tests/TerrainTests.cpp
    tests/TradeTests.cpp
)
target_include_directories(galaxy-tests PRIVATE tests)
target_link_libraries(galaxy-tests PRIVATE galaxy-logic)
target_compile_definitions(galaxy-tests PRIVATE GALAXY_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
# Drawing the planets takes many seconds without optimisation, so these are also optimised
# in debug builds.
if(NOT MSVC)
    set_source_files_properties(
        src/render/Landscape.cpp src/render/LiquidMotion.cpp src/render/MountainSheet.cpp
        PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Debug>:-O2>")
endif()

foreach(area ai audio colonization conquest construction diplomacy economy input landscape match options outcome repairs research saves ships terrain trade)
    add_test(NAME ${area} COMMAND galaxy-tests ${area})
endforeach()

foreach(target galaxy-logic galaxy-master galaxy-tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
