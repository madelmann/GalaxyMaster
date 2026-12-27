# Galaxy Master 0.1

A small, deliberately limited C++20 / SDL3 foundation for the Galaxy Master RTS project.

## Current prototype

- Procedurally generated 2D galaxy with an editable per-biome planet count and deterministic seed.
- Four planet biomes: Thea, Desert, Vulcanic and Ice, each with a matching image, random size and resources.
- One player faction with a homeworld and one scout ship.
- All generated planets are revealed for the current galaxy-view milestone; sensor discovery remains in the gameplay direction.
- Continuous ship movement in world coordinates.
- Camera panning and zooming.
- Select the scout and issue a move order with the right mouse button.
- The Command Centre is placed automatically near the centre of the homeworld at game start.
- Continuous zoom from the galaxy overview into the homeworld's circular, tile-based surface.
- Simulation update is time-based and separate from rendering.

Every generated planet receives a deterministic prototype surface from its biome, galaxy seed, and radius. Planet sizes use proportionally sized square maps, so smaller planets have fewer buildable and navigable surface cells while retaining the same close-up tile scale. Planet surfaces share the galaxy camera and renderer. Tiles stay hidden at the galaxy overview. The biome image begins crossfading into tiles when the homeworld-equivalent diameter reaches 360 screen pixels; tiles are fully visible at Level 2 (zoom about 13.24). Zooming back out reveals the image in reverse. Ships become visible at a 480 pixel homeworld diameter while this transition is underway. The ship threshold is a screen-size setting; physical size varies with monitor size and display scaling. The test command center has a 3×3 footprint; its footprint cells can be defined independently of the sprite’s visual size. Placement previews show green footprint tiles when valid and red when blocked, off-planet, or too zoomed out. It has no cost or production behavior. Planetary units are not implemented yet. This is a technical prototype, not a complete game. There is no economy, combat, AI, multiplayer, or save system.

The initial galaxy setup is defined in `Game::initialize`: 8 additional planets per biome plus the fixed Thea homeworld (33 total), with a deterministic seed and editable position bounds/spacing. All surface tiles, including water/sand and grass/sand transitions, live in one complete-tile atlas. It contains 47 neighborhood shapes per transition pair. The renderer makes one pass over the map and draws each tile once with the same opacity. Rebuild the atlas after changing source artwork with `python3 tools/generate_planet_surface_atlas.py` (requires Pillow).

Planet surface grids support square sizes from **1×1 to 32×32 tiles**. Generated maps scale with planet radius relative to the 32×32 homeworld; biome terrain patterns are deterministic from the galaxy seed and planet ID. The legacy 48×48 loader remains available for importing old data. Zoom mode is set in `config.ini`: `continuous` zooms freely around the cursor, while `stepped` uses three levels—Level 1 at 100% tile size (zoom 35.31), Level 2 at 24 px per homeworld map cell (zoom about 13.24), and Level 3 at the far view (zoom 3.10). Stepped transitions take one second, and further wheel input is ignored until the current transition is 75% complete. The image-to-tile blend fades the planet image and complete surface tiles with complementary opacity.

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
cmake --build build --parallel 1
./build/galaxy-master
```

The first CMake configure downloads SDL3 from its official Git repository, so an internet connection is required once. The SDL3 source is built as part of this project. The supplied JPEG biome images are converted to color-key BMPs for SDL_LoadBMP with `python3 tools/convert_planet_jpegs.py` (requires Pillow).

## Controls

- Left mouse button: select the scout ship
- Right mouse button: order the selected ship to move
- 1: toggle command-centre colonization mode; left-click an unowned planet to colonize it
- B: toggle Kommandozentrale placement; hover shows a 3×3 preview, left-click its center tile to place
- Bottom interface: click the planet-selection button to colonize or the Kommandozentrale button to place buildings
- Mouse wheel: move one zoom level in or out around the cursor; transitions take one second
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
