# Galaxy Master – Game Design

**Status:** Working concept for the first playable prototype. This records agreed direction without pretending that every mechanic is specified.

Status labels: **Decided** = explicitly agreed; **Proposed** = suggestion only; **Open** = unresolved.

## 1. High-level concept
**Decided:** Galaxy Master is a space-based RTS inspired by Anno 1602, but with a stronger focus on exploration, expansion, fleets, and real-time combat than on trade and complex production chains. The intended loop is to establish a home base, explore a galaxy, discover and settle additional planets, develop a simple economy, produce ships, and defeat rival factions militarily.

At match start and whenever a faction successfully colonizes or conquers a planet, ownership changes on the planet and a command centre is placed automatically in the centre of the planet. If the exact centre or some of the surrounding footprint is impassable or occupied, the placement searches outward for the nearest valid location near the centre.

The project deliberately starts with a low complexity target. The first objective is a small, complete, playable game loop.

## 2. Basic match flow
**Decided:**
1. Each faction starts on its own home planet.
2. The player develops a small starting base.
3. Buildings generate a simple supply of resources.
4. Resources are spent on buildings and units/ships.
5. Ships explore the galaxy and discover planets.
6. Additional planets can be settled or conquered.
7. Players build fleets, defend territory, and attack opponents.
8. The match is ultimately decided by military defeat of the opponent/faction.

**Open:** Starting buildings, resource quantities, exact victory conditions, and combat rules.

## 3. Economy and production
**Decided:**
- Resource production is initially simple.
- Buildings or planets may generate resources over time.
- Resources are used to construct buildings and produce units.
- Resources are stored globally per faction. Planet deposits and production do not require resource transport between planets.
- Credits are the global faction currency.
- Industry, energy and research are planetary production types and are not held as global stockpiles.
- **Industry** is used by the planet that produces it. It contributes directly to that planet's construction queue for buildings and, later, ships or units.
- **Energy** is managed locally on each planet. Windtraps and other power buildings increase planetary energy capacity, while buildings or units may consume it. If demand exceeds supply, the planet's industry and research slow down in proportion (supply ÷ demand); no building is disabled. Only completed buildings use energy, and a shortage does not prevent construction.
- **Research** is produced locally by planetary buildings, but research points are pooled into the faction-wide research budget.
- **Credits** are stored globally per faction and are spent for construction, maintenance and purchases. Industry is not transported between planets; research and credits can be shared faction-wide.
- The initial building set includes a command centre, a 2×2 drilling tower and a 2×2 iron mine. The drilling tower costs 150 credits and increases planetary industry by 2; the iron mine costs 200 credits and increases planetary industry by 3.
- Barracks, repair facility, starport and windtrap are available as prototype buildings. Windtraps increase planetary energy; drilling towers and iron mines increase planetary industry. Each command centre earns 2 credits per second, so a faction always has some income and colonies are worthwhile.
- No Anno-style complex production chains, goods circulation, or detailed transport logistics are required initially.
- The economy may be expanded later.

**Open:** Resource list and balance; whether production belongs to buildings, planets, or both; construction/production timing; storage limits.

## 4. Galaxy and planets

### Galaxy
**Decided:**
- The game contains a galaxy with multiple planets.
- Ships travel through space between arbitrary positions; movement is not restricted to a fixed route graph.
- Planets are initially hidden from each player.
- A planet is discovered automatically when it enters the sensor/sight range of one of that player's ships.
- Discovery is player-specific; one player's discoveries are not automatically shared with another.

**Prototype exception:** The current galaxy-view milestone reveals all generated planets at startup so biome distribution and placement can be reviewed. Re-enable sensor-based visibility for the playable exploration loop.

**Proposed:** Discovered planets remain visible on that player's galaxy map. Planet details might be revealed progressively.

**Open:** Whether discovery reveals only a marker or also type/resources; whether old discoveries remain permanently known; what else sensors reveal.

**Rendering direction:** Galaxy, planets, and planetary surfaces share one continuous zoomable world. Close zoom reveals pixelated circular terrain; at a farther zoom level the tiles switch to one planet image. Ships and buildings use progressively closer zoom levels, with ships disappearing first as the camera pulls back while planet images remain visible.

### Planet types and sizes
**Decided:**
- Planets have different types and different sizes.
- Initial biomes are Thea (Earth-like), Desert (Dune-like), Vulcanic, and Ice.
- Types can differ in environmental properties and available resources.
- Size is independent of type; planets of the same type need not be the same size.

### Prototype surface terrain types and transitions
**Decided for the first draft:**
- Every ground feature is represented by a terrain tile. Vegetation is not a separate surface overlay; scrub and oasis ground, if present, are terrain types.
- Thea uses grass, sand/beach, and water. Allowed adjacent pairs are grass–sand and sand–water; grass and water do not touch directly.
- Desert uses dunes, scrub, and rock. Allowed adjacent pairs are dunes–scrub and dunes–rock; scrub and rock do not touch directly.
- Vulcanic uses basalt, ash, and lava. Allowed adjacent pairs are basalt–ash and basalt–lava; ash and lava do not touch directly. The first draft may reuse Desert artwork as a visual placeholder; bespoke Vulcanic art is deferred.
- Ice uses snow, bare ice, and frozen water. Allowed adjacent pairs are snow–bare ice and bare ice–frozen water; snow and frozen water do not touch directly.
- Each allowed terrain pair has its own complete-tile transition set. Missing artwork may use a temporary existing tile as a placeholder. Terrain graphics are baked into atlas tiles and rendered in the same single tile pass; runtime does not layer coast or vegetation graphics over terrain.

**Proposed:** Planet types are data/configuration where practical, describing visuals, environmental properties, terrain distribution, and possible resources.

**Open:** Terrain effects on movement/building/combat; relation between planet size and map dimensions.

## 5. Species and factions
**Decided:**
- Each species is a playable faction.
- Each player controls a species; AI can control a species too.
- Each species has a characteristic home-planet type.
- Initially, species differ mainly in their tolerance/adaptation to planet types.
- Other bonuses (production, shipbuilding, combat, special abilities) are deferred.

A **species** defines faction characteristics. A **player/controller** makes decisions and may be human or AI; do not conflate the two.

**Proposed:** Use a small set of tolerance levels (e.g. ideal, suitable, harsh, uninhabitable) if useful for the first version.

**Open:** Exact tolerance levels/effects; whether harsh planets are impossible or merely less productive; possible technology/building/terraforming effects.

## 6. Starting conditions
**Decided:** Every species/player starts on its own home planet and explores the galaxy from there.

**Proposed:** The starting setup may include a small base, initial resources, and a limited number of ships.

**Open:** Exact starting buildings, units, and resources; whether the home planet is fully known/settled at match start.

## 7. Exploration and visibility
**Decided:** Planets are hidden until discovered automatically by a ship entering sensor range. Sensor range can belong to a ship and could later vary by ship type or technology.

**Open:** What information discovery reveals; whether sensors reveal enemy units/other objects; whether knowledge can become stale.

## 8. Combat and victory
**Decided:** Combat and military expansion are central. Ships and fleets are important. The intended match outcome is military defeat of the opponent.

**Open:** Weapons, defenses, targeting, damage, ship roles; whether combat occurs in space, on planets, or both; precise victory/defeat conditions.

## 9. AI and multiplayer
**Decided:**
- First target is single-player with a simple AI opponent, if a basic AI proves feasible.
- A rule-based AI is sufficient initially; it need not be strategically sophisticated.
- Multiplayer is a possible later feature, not an initial requirement.

Multiplayer is not assumed to be easier than AI: networking, synchronization, authority, latency, and disconnect handling add complexity. Keep future options in mind without designing the prototype around speculative multiplayer requirements.

## 10. First prototype direction
**Decided direction:** Keep scope deliberately small: one or a few species, a small set of planet types, simple resources, basic buildings and ship production, exploration/discovery, basic ship movement, a basic combat loop, and a simple AI. The exact implementation order remains open.

## 11. Deferred features
Do not treat these as initial requirements unless explicitly brought back into scope: complex production chains/logistics; sophisticated AI; multiplayer; elaborate diplomacy; technology trees and terraforming; complex intelligence systems; realistic ship physics.
