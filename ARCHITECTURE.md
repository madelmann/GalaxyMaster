# Galaxy Master – Architecture Notes

**Status:** Describes the current code and the agreed direction, not a final detailed design  
**Repository:** `git@github.com:madelmann/GalaxyMaster.git`  
**Development branch:** `feature/master` (reported by the user)

Status labels: **Decided** = agreed; **Proposed** = suggestion; **Open** = unresolved.

## 1. Rewrite and legacy assets
**Decided:**
- The new implementation is a C++ rewrite; do not incrementally modernize the Delphi application.
- Legacy code is reference material for concepts, formats, and assets, not an architectural constraint.
- Existing assets in `data/` are candidates for reuse.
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
- Persistence: `MatchSave` turns a match into bytes and back, `SaveFolder` keeps the files. Only for single player.

## 4. Unified galaxy and planet rendering
**Decided:** Galaxy overview and planetary surface are part of one continuous 2D world, rendered by one scene and viewed through one camera. There is no separate planet screen or planet camera.

Planets are compact, round bodies in galaxy world coordinates. At close zoom each generated planet shows terrain tiles cut off at its round rim. Tiles that the rim crosses are visible but not usable; the rules only use tiles that lie completely inside the circle. Generated prototype maps scale with planet radius, using a 32×32 homeworld as the reference; smaller planets therefore have fewer surface cells. Maps remain deterministic from the galaxy seed, planet ID, and biome. Each of the four biomes has its own prepared image, converted to a color-key BMP for SDL_LoadBMP. Zoom level controls detail: buildings and surface tiles disappear as the camera pulls back; biome images and ships remain visible at galaxy distance, where `render/ShipGroups` joins ships that are close to each other. The exact transition thresholds are presentation settings and can be tuned from playtests.

Planet surface tile data does not define the planet's world size. The tile grid is fitted inside the planet's circular footprint; tile artwork pixels, world geometry, collision geometry, and navigation resolution remain separate.
Building footprints are logical tile sets. Visual sprite pivots are separate offsets in tile units, so asymmetrical buildings can be centered independently from their placement footprint.

## 5. Planet map and tile assets
**Decided direction:**
- Reuse suitable graphics from `data/` as source art where practical.
- Legacy terrain artwork and map data are reusable inputs, not requirements for the new world scale or shape.
- Planet surface grids support square sizes from 1×1 to 32×32. Generated prototype maps scale with planet radius instead of using 32×32 for every planet. The legacy 48×48 loader remains available for importing old data.
- Implement new C++ world/map structures; do not couple them to Delphi records or globals.
- Tile artwork dimensions, logical world dimensions, collision geometry, and navigation resolution are separate concepts.

`world/PlanetGenerator` creates the maps. `sampleForm` describes each `PlanetForm` by a height, whose lowest points are filled with liquid, and by where mountains rise. `BiomeTraits` changes the share of liquid and the width of the mountains for each biome, so that all biomes can share the forms. All biomes share four kinds of terrain (liquid, open ground, cover, mountain) with fixed distances between them, so that every tile needs at most one transition. Maps are stored in saved games as tile indices; the indices of older files keep their meaning.

Special sites are part of `PlanetMap` and saved with it. `generatePlanetMap` places the numbers that `siteCounts` in `world/SpecialSites` rolls from the seed of the map, each as far from the others as possible. `SurfaceBuilding::mMatchingSite` in the building definitions says which site a building needs; `canPlaceSurfaceBuilding` allows it on blocked ground there, and `Economy` asks `siteFactor` for the bonus, so nothing about it is stored with the building. `isMovedOntoSite` moves a building under the pointer to where it gets the bonus, `PlacementService::findSite` does the same for computer players. The pictures come from `tools/generate_site_sprites.py`.

`PlacementService::findCommandCenter` picks among the sites with much room around them by a hash of the surface, so the result needs no storage. Everything that starts at the settlement, such as the building sites of the AI and the camera, asks for the command centre instead of the middle of the planet.

Planet surfaces are isometric, the galaxy is not. The tile grid stays square; `gridToGalaxy` and `galaxyToGrid` in `world/PlanetMap` place it in the galaxy as a disc turned by 45 degrees and half as high. Everything that stands on a planet gets its position from `planetMapTileCenter`, so drawing, input and combat agree. `render/Landscape` computes each surface as one picture without SDL; `LandscapeQueue` does this in the background for all planets of a match: the planet in view first, then discovered ones, then the others by their distance from home. The match only waits for the planet in view when it starts. `Renderer` keeps a reduced picture of every planet and at most 256 MB of full ones, those seen last; a dropped one is computed again when it is needed. Until a surface is ready, the image of the planet stays. Each picture knows which tile's mountain a pixel shows. `MountainSheet` cuts these parts out, and `Renderer` draws those in front of a building again right after the building. Water and lava stay still in the picture itself; `LiquidMotion` adds moving light on a coarse grid over the open liquid (`LiquidGrid`), so the surface never has to be computed again for it. Nothing of this is written to the disk.

The tile atlases are no longer drawn, but the terrain tests still use them.

`tools/generate_planet_surface_atlas.py` makes the atlases from the textures in `data/Images/Surfaces/Terrain`; the colours of each biome are set there.

**Open:** Several variants of each ground, so that the tiles repeat less visibly.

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

The prototype uses the following boundaries:
- `Input` translates SDL events and UI hit-testing into two separate lists. `GameCommand` values change the match and are the only ones multiplayer would send; `ViewCommand` values only affect the local camera, selection, and interface.
- `WorldRules::execute` is the single entry point that validates and applies a `GameCommand`, for players and AIs alike. Commands name what they affect (such as ship IDs) and never depend on a local selection.
- `WorldState` owns the galaxy, planet maps, factions, ship collections, construction orders, and typed building instances.
- `StartScreen` owns the start screen's geometry and the choices made there (`MatchOptions`); the simulation is paused while it is shown.
- `MatchSetup` turns those options into galaxy and faction setup for match initialization.
- `WorldRules` owns match setup, colonization, command-centre placement, building placement and demolition, construction, research, and the timing of economy updates.
- `Economy` derives colony and empire output from buildings on demand; no output is cached. `Buildings` holds the building definitions, `Technologies` the technology definitions and unlock checks.
- `Game` submits commands and owns the `WorldState`, the interaction mode, the AI controllers, and the `PresentationState` (camera).
- Game commands carry controller IDs; the rules check that the controller owns what it commands. Selections, including selected ships, belong to the interface state.
- `PlacementService` owns building-placement validity and command-centre search.
- `BottomPanel` owns interface geometry (top bar, bottom panel and research window) and hit-testing; `RendererInterface.cpp` draws it.
- `Font` draws text from a TrueType file and makes the glyphs for every size in real pixels when it is first used, so text is as sharp at 4K as at scale 1. `ui/Text.hpp` only knows the average width of a character, because it must work without SDL.
- `OptionsScreen` describes every row of the options as data (`optionsRows`) and lays them out. Rows marked as placeholders stand for what the game does not have yet and cannot be clicked. To make one work, give it a `Setting`.
- `Settings` holds what the player can change. Its defaults come from `data/config.ini`; only that file can switch on debug mode. `settings.ini` in the player's own folder holds what differs from them. `Game::applySettings` makes changes take effect. `KeyBindings` maps keys to actions, and a key never has two.
- `audio/` turns the match into sound, and all of it except `AudioPlayer` works without SDL. `WorldRules::updateCombat` returns the shots and losses of a step. `BattleSounds` picks what the local player can see and hear of them, `MatchMood` derives from them whether there is a battle, with minimum times for battle and calm, and `MusicDirector` picks the piece for it. `ShipVoices` lets the ships answer an order once the rules have accepted it. `Mixer` adds everything up; `AudioPlayer` owns the files and the sound card. SDL calls the mixer in a thread of its own, so `AudioPlayer` locks the stream around every change. Music stays compressed in memory and is decoded while it plays. The rules know nothing about sound, and nothing about it is saved.
- `GameContext` provides the renderer with the complete world and UI context for one draw call.
- `Renderer` remains the one unified SDL scene and delegates internally to galaxy, planet, placement, building, ship, and interface drawing methods.
- The `galaxy-logic` library holds everything that works without a window: rules, economy, AI, world, input translation and interface layout. It is not linked to SDL. The game and the tests both use it.
- `Platform` owns SDL window lifecycle, fullscreen, cursors, and input. It also chooses a whole-number scale from the window's pixel size (2 at 4K). Camera, interface layout and mouse positions all use screen coordinates, which are pixels divided by that scale; `Renderer` enlarges the whole picture, map included, by the same factor. All pixel sizes in this document are screen coordinates.
- Movement and camera transitions use a 60 Hz fixed simulation accumulator; rendering remains frame-driven.

**Open:** Interpolation and threading model.

## 8. Players and AI
**Decided:** Player/controller is distinct from species/faction; a controller can be human or AI.

**Decided direction:** Keep AI decision-making separate from core simulation rules. Where practical, AI should issue the same game commands as a human player.

- `AIProfile` selects the building plans and fleet size of `NeutralAI`, and its aggression decides about war and peace; `createMatchSetup` deals both from the seed. `Difficulty` comes from `MatchOptions`; all its numbers are in `tuning` in `NeutralAI.cpp`.
- Trade routes are stored in `WorldState::mTradeRoutes` with what the buyer wants. `trade::canBuyFrom` and `trade::canBuyResearchFrom` decide who may trade, for commands, windows and AIs alike. `trade::routeStates` derives what they move, and why not more, from the current output; `WorldRules::updateConstruction` ends invalid routes and moves industry and credits in the same step. `SetTradeRoute` is the only command for creating, changing and ending a route, for players and AIs alike. `SetTradeOffer` sets `Planet::mIndustryOffer`, what a planet sells; it is cleared when the owner changes. `ui/TradeWindow` turns the window's buttons into that command without SDL.
- Research exchanges are stored in `WorldState::mResearchRoutes`, between factions instead of planets. `trade::researchRouteStates` derives what they move, in several rounds so that resold research does not depend on the order of the routes. `WorldRules::updateEconomy` settles them for all factions in the same whole-second step, which is why `WorldState::mEconomySeconds` is shared. The commands are `SetResearchRoute` and `SetResearchOffer`.
- The seller's price is `Planet::mIndustryPrice` or `Faction::mResearchPrice`. A route stores the highest price that the buyer has accepted, which comes with its command. So a price that rises at the same moment as an order never costs the buyer more than it agreed to; the route reports `RouteLimit::Price` and moves nothing.
- Neutral planets are factions with `Faction::mIsNeutral` and the `Neutral` profile. `WorldRules::updateOutcome` leaves them out when it looks for the winner.
- `core/Diplomacy` holds the rules for relations. `WorldState::mRelations` has one entry per pair of factions that has met; how they stand to each other is derived from both attitudes and never stored. `diplomacy::isAtWar` decides who fires without an order, `diplomacy::canAttack` which orders are allowed. Players and AI change relations with the same commands. Decisions that wait for the player are derived from the relations, while `NoticeLog` in `ui/NoticeLog` turns changes in relations and trade into messages for one player's window. It remembers what it has reported about trade for a while, because credits hover around zero and computer players often renew their purchases. It is not saved: after loading, the present state counts as known.

## 9. Multiplayer
**Decided:** Multiplayer is the intended heart of the finished game, but not part of the first milestone.

Avoid choices that needlessly prevent future multiplayer, but do not add server authority, deterministic lockstep, replication, or synchronization machinery without a concrete requirement and design discussion.

## 10. Current state and next target
- Galaxy and surface rendering share one camera and renderer.
- Every planet, including the homeworld, uses a generated surface map clipped to a round body at close zoom. The legacy map loader is currently unused.
- Planet images and types map one-to-one across Thea, Desert, Vulcanic and Ice; every generated planet has tile surface data.
- Galaxy setup uses a count per biome that follows from the chosen galaxy size, a deterministic seed, random positions, random sizes/resources, and overlap spacing. The player's homeworld is still fixed at the centre, which is reserved for the central civilization; see "Conflicts" in `CLAUDE.md`.
- Buildings are selected in the bottom panel and placed with left-click on passable, unoccupied cells of an owned planet. A building's picture is fitted into its visual size, stands on the lower edge and may rise up to 0.75 tiles above it. `mPictureScale` in the building and ship definitions then resizes it without touching the rules; buildings have one factor for each of the two styles of artwork. The selection marker and the red frame of a target follow the picture; buildings further down the map are drawn over those behind them. Footprints are explicit relative tile offsets, independent of visual size; the command centre reserves all nine cells. The placement preview colors its footprint green when valid and red when blocked or off-planet; zooming out to the galaxy view ends placement. The planet's industry completes the building over time (a queue of up to five orders per planet).
- The prototype places the Kommandozentrale automatically on the player's homeworld at game start. Planet ownership is stored on the planet by faction ID. Colonization or conquest updates that owner and reuses the command-centre placement operation.
- Planet images crossfade into surface tiles from 47% of the Level 2 zoom, and tiles are fully visible at Level 2; zooming back out reveals the image in reverse. Ships are visible at every zoom level; `Camera::shipScreenSize` keeps small ones between 24 and 96 pixels wide and draws large ones larger.
- Ships are shown in 16 directions (`render/ShipHeading`). A sprite sheet holds 8 or 16 square pictures, clockwise from up, and its width tells which. With 8, the renderer turns the picture before a missing direction by 22.5 degrees while drawing, so no further artwork is generated or stored.
- Zoom mode is selected in `config.ini`. Continuous mode zooms freely around the cursor; stepped mode has three levels: Level 1 with 64 px per cell (full detail), Level 2 with 16 px per cell (homeworld 512 px wide) and Level 3, the galaxy view, with the homeworld 100 px wide. Levels 2 and 3 are set in `config.ini` (`zoom_level2_tile_pixels`, `zoom_level3_planet_pixels`) and stored in `Camera::mZoomLevels`. Stepped transitions take one second, and further wheel input is ignored until the zoom has covered 75% of its distance to the target level. During the Level 3–Level 2 transition, complete planet tiles and the biome image crossfade with complementary opacity. Each biome has its own surface atlas with the same layout: the base tiles and 47 complete neighborhood shapes for liquid, cover and mountains; one pass draws all map cells with the same opacity.
- The start screen chooses the galaxy size (17, 33 or 57 planets), seed, home biome, opponents, their behaviour and difficulty, and starting credits. At the start each faction only knows its homeworld.
- `ui/Text` words and wraps the descriptions of buildings and ships without SDL. A test makes sure that each fits into two lines of `BottomPanel::detailsRect` in the smallest window (800 pixels).
- `Game::limitCamera` keeps the camera at the homeworld as long as `hasGalaxyMap` is false; the same condition hides the minimap. `ui/ViewLimits` holds all of these conditions: `viewArea` is the part of the galaxy that the camera can reach and the minimap shows, `farthestZoomLevel` decides from the Starport and Deep Space Reconnaissance which zoom levels are open, `Camera::limitZoom` closes the others, and `Camera::keepNear` limits scrolling. The rules know nothing about it.
- Each `Faction` has an `ExploredMap` (cells of 10×10 world units) and a list of discovered planets. `explore` in `world/Exploration.cpp` is the only place that extends them, called for moving and new ships and for own planets. A planet counts as discovered once the fog has lifted from the first part of it. The renderer turns the local player's map into one small fog texture for the galaxy and the minimap and draws it over planets and buildings, so a planet can be partly covered; ships are drawn on top.
- Ship orders are `ShipOrder`s in `WorldState::mShipQueues`, one queue per Starport. `WorldRules::updateConstruction` splits a planet's industry evenly between its active queues.
- Ships never overlap: `navigation::updateShip` moves one ship at a time and rejects any step into another ship. Idle ships of the same faction are shifted sideways to let it pass; around rivals and moving ships it follows their outline on one side until it is closer to its destination than where the detour began, and gives up after 60 seconds. `WorldRules::moveShips` gives each ship of a group its own free place, and a ship whose place was taken meanwhile picks the nearest free one. Ships and planets do not collide.
- `NeutralAI` uses the same commands and only the knowledge of its own faction: it keeps one scout flying to the nearest unexplored space and orders a colony ship whenever a discovered planet is free. It keeps one warship plus one per four planets (at most six), sends them after rival ships in sight, attacks the nearest known rival planet once it has at least three, and otherwise holds them at the homeworld. Ships count by their upkeep in fighters. With Heavy Weapons, half of a fleet of four or more is left to the ships of the Large Starport, of which it always orders the type it has least. If it loses its homeworld, it goes on from another of its planets. Every two seconds it compares each of its planets with a build plan (homeworld, science colony or wealth colony, depending on the planet's research richness) and orders the first missing building, or a Windtrap where energy runs short. The plans in `NeutralAI.cpp` are lists of building types; nothing about their progress is stored, so destroyed buildings are ordered again.
- `WorldRules::updateCombat` runs after `updateShips`: it collects the damage of all shots of a step before applying it, so the result does not depend on the order of the ships. Weapon and hull values belong to `ShipDefinition` and `BuildingDefinition`; buildings without hit points cannot be attacked. `ShipDefinition::mStrongAgainst` names the type a ship beats, and `shotDamage` applies the factor; the same field makes that type its preferred target, for the rules as well as for the AI.
- With several wars, `NeutralAI::enemyCount` (without neutral planets) lowers `peacePrice`, keeps `commandDiplomacy` from starting another war and holds guards back in `commandShips`. `mainEnemy` is the only one it does not offer peace to. `commandWarship` ranks armed ships near its own planets above all other targets. All of this is derived from the world with every decision; nothing is stored.
- `NeutralAI::mSightings` holds the rival warships an AI has seen, updated by `watchRivals` with every decision and saved. `wantedFleet` turns them into the share of each ship type; without sightings it is the usual mix. Fighters only make way for larger ships once there is a Large Starport.
- `WorldRules::updateRepairs` runs after `updateCombat`. The Repair Stations of a planet share their rate (`BuildingDefinition::mRepairRate`) evenly among the owner's damaged ships over the planet (`isInRepairRange`) and its damaged buildings, and the owner pays per hit point. `BuildingDefinition::mShipRepairRate`, used by the command centre, is added for ships only and does not depend on the planet's efficiency. Buildings chosen with the `RepairBuilding` command (`BuildingInstance::mIsRepaired`) are repaired afterwards at `kOrderedRepairRate` each. AI warships return to the homeworld below half their hull, and between fights with any damage.
- `AttackBuilding` sends warships against one building (`Ship::mTargetBuildingId`), which then takes precedence over everything else in range. Which of the two orders a click gives depends on the zoom level and is decided in `Game::attackAt`, not in the rules.
- Destruction: `WorldRules::updateCombat` returns what was destroyed in the step. `Game` passes it to `render/Explosions`, which keeps what the local faction can see or has lost; explosions are pictures only and are not saved. Destroyed buildings become a `Ruin` in `WorldState::mRuins`, which is saved and removed by the next order or command centre on an overlapping footprint. `ruinPicture` makes the pictures of the ruins from those of the buildings while the game loads, so new buildings need no extra artwork.
- Conquest: `AttackPlanet` sends warships against a planet's defences and then its command centre. `dropUnheldPlanet` ends all construction when the command centre is gone and makes the planet ownerless when no defence is left either. `colonizePlanet` places a new command centre and hands the remaining buildings to the new owner.
- `WorldRules::updateOutcome` ends each simulation step: it advances the match clock, marks factions without planets and colony ships as defeated and sets `WorldState::mWinnerFactionId`. `Game` announces the local player's result once in `ResultScreen`, on top of the paused map.
- Saved games: a file holds the whole `WorldState`, the computer players, the camera position and the stored groups of ships, so nothing is generated again when it is loaded and the match goes on exactly as before. In `MatchSave.cpp` one `transfer` function per structure names its fields for writing and reading. A new field in a saved structure has to be added there, a new last value of an enumeration in `kLastValue`, and `kSaveVersion` raised. Files from `kOldestSaveVersion` on can still be read: a `transfer` function leaves out fields that are newer than `SaveStream::version()`, and they keep their defaults. The comment at `kSaveVersion` lists what each version added. Raise `kOldestSaveVersion` only when a change cannot be handled that way; all other versions are refused. The speed and sensor range of ships are taken from their definitions again when a file is loaded, so that changes to the balance apply to running matches. The format is binary and little endian, with a checksum. The interface's state (selection, open windows, messages) is not saved.
- The autosave and the quicksave are slots of their own (`kAutosaveSlot`, `kQuicksaveSlot`) that only the game writes; `SaveScreen` lists them first and offers them only for loading.
- `SaveFolder` writes a new file completely before it replaces the old one. `Platform::saveDirectory` names the folder, so the rest does not depend on SDL.
- `Camera::keepInside` limits every camera movement, so the view between the top bar and the bottom panel never shows space beyond the galaxy.

The next steps are listed in `CLAUDE.md`.

## 11. Open architectural questions
- Exact directory structure and formats under `data/`.
- Whether a conversion pipeline is needed.
- Planet map dimensions and coordinate scale.
- Asset metadata format.
- Rendering layers and animation model.
- Navigation representation for planet and space.
- Collision geometry for differently shaped ships/buildings.
