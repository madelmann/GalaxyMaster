# Galaxy Master 0.1

A small, deliberately limited C++20 / SDL3 foundation for the Galaxy Master RTS project.

## Current prototype

- Procedurally generated 2D galaxy (deterministic seed).
- Several planet types, sizes and resource profiles.
- One player faction with a homeworld and one scout ship.
- Planets are hidden until discovered by a ship's sensor radius.
- Continuous ship movement in world coordinates.
- Camera panning and zooming.
- Select the scout and issue a move order with the right mouse button.
- Continuous zoom from the galaxy overview into the homeworld's circular, tile-based surface.
- Simulation update is time-based and separate from rendering.

The homeworld surface currently uses a static legacy sample map. Planet surfaces share the galaxy camera and renderer. Between 180 and 260 screen pixels in homeworld diameter, the Dune image fades into the tile surface; tiles are fully visible from 260 pixels (about 4.48 camera zoom) inward. Ships disappear below a 480 pixel homeworld diameter so they are hidden before the surface transition. These are adjustable pixel thresholds; physical size varies with monitor size and display scaling. Buildings and planetary units are not implemented yet. This is a technical prototype, not a complete game. There is no economy, combat, AI, multiplayer, or save system.

The current camera zoom range is **180/58–53.0** (about **3.10–53.0**). For the 58-unit homeworld and its 48×48 surface grid, that displays the planet at roughly **180–3,074 screen pixels** across, with tiles ranging from about **3.75–64 screen pixels**. The zoomed-out limit is where the homeworld reaches the Dune image threshold; the zoomed-in limit makes a 64×64 source tile render at native pixel size. These values are intended as practical tuning points and can change with the surface scale.

## Requirements (Ubuntu)

- CMake 3.24 or newer
- Git
- A C++20 compiler (GCC 12+ recommended)
- SDL3 build dependencies (CMake FetchContent downloads and builds SDL3)

Install common build tools:

```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config
```

SDL3's own build may require the development packages for your platform. On a minimal Ubuntu installation, install the X11/Wayland, audio and input development libraries recommended by the SDL3 documentation.

## Build

From the project directory:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/galaxy-master
```

The first CMake configure downloads SDL3 from its official Git repository, so an internet connection is required once. The SDL3 source is built as part of this project.

## Controls

- Left mouse button: select the scout ship
- Right mouse button: order the selected ship to move
- Mouse wheel: zoom in / out around the cursor
- WASD or arrow keys: move the camera
- Home: return camera to the starting area
- Escape: quit

## Project structure

```text
src/
  core/        Game loop and high-level coordination
  world/       Galaxy, planets, species and faction data
  navigation/  Continuous movement prototype
  render/      SDL3 rendering and camera
  input/       Mouse and keyboard handling
```

## Design notes

The world model does not depend on SDL. World positions use floating-point coordinates and are independent of screen pixels. Planet discovery is stored per faction. Rendering only displays planets discovered by the local player.

The current movement is intentionally direct steering rather than full pathfinding. The next navigation milestone can replace it with A* without changing the galaxy data model or renderer.
