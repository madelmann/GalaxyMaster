# Galaxy Master – Architecture Notes

**Status:** Initial direction, not a final detailed design  
**Repository:** `git@github.com:madelmann/GalaxyMaster.git`  
**Development branch:** `feature/master` (reported by the user)

Status labels: **Decided** = agreed; **Proposed** = suggestion; **Open** = unresolved.

## 1. Rewrite and legacy assets
**Decided:**
- The new implementation is a C++ rewrite; do not incrementally modernize the Delphi application.
- Legacy code is reference material for concepts, formats, and assets, not an architectural constraint.
- Existing assets in `Data/` are candidates for reuse.
- The old Delphi Planet Editor and Planetmap Editor are no longer intended to be maintained. Preserve useful exported assets/data.

## 2. Technology
Current project direction: C++20, SDL3, and CMake. Verify the actual build configuration before changing versions or dependencies.

## 3. Separation of responsibilities
**Decided direction:** Keep simulation/game rules independent from SDL and rendering wherever practical.

Conceptual responsibilities (not a mandate for one class/module each):
- Core/game loop: lifecycle and update coordination.
- World/simulation: game entities and rules.
- Galaxy: planets, galaxy positions, discovery state, space movement context.
- Planet world: local map, terrain, buildings, and units.
- Navigation: reusable pathfinding and movement queries.
- Rendering: one SDL scene for the continuous galaxy-to-surface world.
- Input/UI: translate user input into game commands.
- Persistence: save/load, to be designed later.

## 4. Unified galaxy and planet rendering
**Decided:** Galaxy overview and planetary surface are part of one continuous 2D world, rendered by one scene and viewed through one camera. There is no separate planet screen or planet camera.

Planets are compact, round bodies in galaxy world coordinates. At close zoom the homeworld surface appears as a pixelated circular arrangement of terrain tiles. Each of the four biomes has its own prepared image, converted to a color-key BMP for SDL_LoadBMP. Zoom level controls detail: ships disappear first as the camera pulls back, buildings next, then surface tiles; biome images remain visible at galaxy distance. The exact transition thresholds are presentation settings and can be tuned from playtests.

Planet surface tile data does not define the planet's world size. The tile grid is fitted inside the planet's circular footprint; tile artwork pixels, world geometry, collision geometry, and navigation resolution remain separate.

## 5. Planet map and tile assets
**Decided direction:**
- Reuse suitable graphics from `Data/` as source art where practical.
- Legacy terrain artwork and map data are reusable inputs, not requirements for the new world scale or shape.
- Planet surface grids support square sizes from 1×1 to 32×32. The current sample loader downsamples the legacy 48×48 file to 32×32; generated planets can choose any supported size independently of their sprite dimensions.
- Implement new C++ world/map structures; do not couple them to Delphi records or globals.
- Tile artwork dimensions, logical world dimensions, collision geometry, and navigation resolution are separate concepts.

**Open:** Map generation and dimensions; terrain-specific surface data; layers, autotiling, terrain transitions, and draw order.

## 6. Coordinates, geometry, and movement
**Decided:**
- Movement is continuous/free in 2D world coordinates, not constrained to tile-by-tile movement.
- Sprite dimensions, logical geometry, and navigation representation are independent.
- A sprite's pixel dimensions do not define its collision footprint.

**Decided direction:**
- Prefer one reusable pathfinding implementation for planet and space contexts where suitable.
- The algorithm queries a supplied navigation context (neighbors, passability, movement cost, etc.).
- This does not imply that planet and space share one grid, scale, or topology.

**Movement expectations:** Player issues a destination; units route around blocking buildings/ships where relevant; ships should not overlap or pass through one another. Avoid sophisticated flocking, formation planning, long-term prediction, or realistic inertia initially.

**Open:** Space navigation representation; planet navigation resolution; collision shapes/footprints; dynamic obstacle handling/local avoidance; path smoothing/replanning; performance limits.

## 7. Simulation and rendering
**Decided direction:** Simulation updates are time-based and independent of rendering frame rate. Rendering displays simulation state rather than owning game rules. Input should issue commands to simulation rather than directly modifying rendering internals.

**Open:** Exact timestep/update frequency, interpolation, and threading model unless already established in source.

## 8. Players and AI
**Decided:** Player/controller is distinct from species/faction; a controller can be human or AI.

**Decided direction:** Keep AI decision-making separate from core simulation rules. Where practical, AI should issue the same game commands as a human player.

**Open:** Command interface, AI update cadence, and initial rule set.

## 9. Multiplayer
**Decided:** Multiplayer is a possible future feature, not part of the initial prototype.

Avoid choices that needlessly prevent future multiplayer, but do not add server authority, deterministic lockstep, replication, or synchronization machinery without a concrete requirement and design discussion.

## 10. Current prototype and next target
**Known from project discussion:**
- The initial C++/SDL3 prototype shows a dark galaxy background, a planet marker, a ship marker, and a sensor-range circle.
- The user has successfully run it under Ubuntu.
- Galaxy and surface rendering share one camera and renderer.
- The homeworld uses an imported legacy map clipped to a round body at close zoom.
- Planet images and types map one-to-one across Thea, Desert, Vulcanic and Ice; only the homeworld currently has tile surface data.
- Galaxy setup uses an editable count per biome, deterministic seed, random positions, random sizes/resources, and overlap spacing. The current preview reveals every generated planet at startup.
- The `Kommandozentrale.bmp` test building can be placed on passable, unoccupied homeworld cells with B mode and left-click. Its 192×192 px sprite matches a 3×3 visual size at the 64 px close-zoom tile scale. Footprints are explicit relative tile offsets, independent of visual size; this test building currently reserves all nine cells. The placement preview colors its footprint green when valid and red when blocked, off-planet, or too zoomed out. There is no economy behavior yet.
- The Thea homeworld image crossfades into surface tiles from Level 3 to Level 2: 180 to 768 screen pixels in diameter. Tiles are fully visible at Level 2 (about zoom 13.24); zooming back out reveals the image in reverse. Ships are shown only while the homeworld is at least 480 pixels wide, within this crossfade. These pixel thresholds are approximate and should be tuned by visual inspection; monitor size and display scaling change their physical size.
- Camera zoom has three preset levels: 35.31 (64 px per cell at 32×32, full detail), about 13.24 (24 px per cell, a temporary test setting), and 3.10 (the existing far-view framing). Wheel input moves between adjacent levels with a one-second eased transition, anchored at the cursor. Further wheel input is ignored until the zoom has covered 75% of its distance to the target level. Across the Level 3–Level 2 image-to-tile crossfade, tile layer alpha is compensated for layer count so opaque tile coverage and planet image contribution are 50/50 at the midpoint.
- The prototype setup currently generates 8 additional planets per biome plus the fixed Thea homeworld (33 total), using a fixed seed and ±600 by ±350 world bounds. All are initially revealed for this view milestone; normal sensor-based discovery can return later.

**Suggested next milestone:**
1. Tune the zoom-based detail thresholds and surface framing.
2. Expand building placement rules and add surface units with the same world camera.
3. Add terrain/map data for more planet types.
4. Later add placement, navigation, and simulation rules.

This sequence is a proposal, not an irrevocable plan.

## 11. Open architectural questions
- Exact directory structure and formats under `Data/`.
- Whether a conversion pipeline is needed.
- Planet map dimensions and coordinate scale.
- Asset metadata format.
- Rendering layers and animation model.
- Navigation representation for planet and space.
- Collision geometry for differently shaped ships/buildings.
- Save-game format.
- Simulation timestep and scheduling.
- Whether the first prototype uses one fixed sample planet or generated planets.
