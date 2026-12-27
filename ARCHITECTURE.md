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
- Rendering: SDL-based galaxy and planet views.
- Input/UI: translate user input into game commands.
- Persistence: save/load, to be designed later.

## 4. Galaxy and planetary views
**Decided:** The game needs two complementary views:
1. Galaxy view: galaxy, discovered planets, ships, and space-level information.
2. Planet view: local 2D planet surface/map with terrain tiles and later buildings/units.

The current prototype demonstrates only a rudimentary galaxy view. It does **not** yet contain the intended 2D planetary tile view. The next major visual foundation is a planet-surface view. Do not remove or break the galaxy view while adding it.

## 5. Planet map and tile assets
**Decided direction:**
- Reuse suitable graphics from `Data/`.
- The legacy game used 64×64 pixel tiles; treat this as an initial clue and verify against actual assets.
- The legacy implementation had a 48×48 tile planet map. This is historical context, not a mandatory size for the new engine.
- Implement new C++ world/map structures; do not couple them to Delphi records or globals.
- Tile artwork dimensions, logical world dimensions, collision geometry, and navigation resolution are separate concepts.

**Open:** Asset formats/loaders; whether conversion is needed; new map dimensions and world scale; layers, autotiling, terrain transitions, and draw order.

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
- This is a basic galaxy visualization, not a 2D tile engine.
- The immediate next target is a 2D planet-surface view, reusing existing assets where feasible.

**Suggested next milestone:**
1. Inspect `Data/` and identify representative terrain/tile assets and formats.
2. Load and render one static planet tilemap.
3. Add camera scrolling and zoom for the planet view.
4. Preserve the galaxy view and provide a way to enter/leave a planet view.
5. Later add placement, buildings, units, navigation, and simulation rules.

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
