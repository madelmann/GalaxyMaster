# Galaxy Master – Game Design

**Status:** Working concept. The first milestone, a playable single-player game, is far advanced; see `CLAUDE.md` for what is missing. This records agreed direction without pretending that every mechanic is specified.

Status labels: **Decided** = explicitly agreed; **Proposed** = suggestion only; **Open** = unresolved.

## 1. High-level concept
**Decided:** Galaxy Master is a space-based RTS inspired by Anno 1602, but with a stronger focus on exploration, expansion, fleets, and real-time combat than on trade and complex production chains. The intended loop is to establish a home base, explore a galaxy, discover and settle additional planets, develop a simple economy, produce ships, and defeat rival factions militarily.

At match start and whenever a faction successfully colonizes or conquers a planet, ownership changes on the planet and a command centre is placed automatically. **Decided (2026-12-31):** It has no fixed place such as the middle, because then all settled planets would look alike. The game picks one of the sites with much room around them; which one depends on the surface. Special sites (section 3) stay free. Every planet has room for a command centre.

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
8. The match is won by reaching one of the victory conditions in section 8.

**Decided pacing:**
- A match lasts about 60–120 minutes, depending on the battles; 120 is the upper end.
- The home planet is a short opening. The spaceport should stand after 5–10 minutes, depending on how much the player invests in research.
- Discovering, colonizing and conquering planets starts with the spaceport.
- After 30 minutes at the latest, a player should own at least one colony that adds wealth or research.

**Open:** Starting buildings, resource quantities, and combat rules.

## 3. Economy and production
**Decided:**
- Resource production is initially simple.
- Buildings or planets may generate resources over time.
- Resources are used to construct buildings and produce units.
- Credits and research are stored globally per faction. Industry and energy exist only on the planet that produces them and are lost there when not used. Nothing is transported between a faction's own planets.
- There are no separate raw materials such as ore or crystals, and no food.
- Credits are the global faction currency.
- **Buildings alone decide what a planet produces.** More laboratories mean more research, more industry buildings mean faster construction. There is no job assignment or other fine-tuning of a colony's output.
- **Credits and research** belong to the whole empire, while **industry, energy and the build queue** stay on their planet.
- The **command centre** (like the Kontor in Anno 1602) founds a colony and gives it a small basic output. The **spaceport** (like the Werft) builds ships. Selecting one of them offers what it can construct: buildings on its planet at the command centre, ships at the spaceport. Both are fixed parts of the game; the values of all other buildings may still change.
- **Industry** is used by the planet that produces it, for its own buildings and ships. It cannot be moved between a faction's own planets; only trade with another faction moves it. Small buildings cost industry only, large ones also have a price in credits.
- Each planet has a build queue of up to five orders. They reserve their tiles and are built one after another with the planet's full industry. Any unfinished building can be cancelled; its progress is lost.
- Players can demolish their own completed buildings, without a refund. The command centre cannot be demolished because it holds the colony.
- **Credits** come from command centres and trading posts and pay building upkeep. They also pay for ships and large buildings: a price with the order, refunded if it is cancelled, and upkeep. Industry decides how fast a fleet is built, credits how large it can be. Founding a colony costs nothing beyond its colony ship.
- **There is no debt.** Without credits nothing new can be ordered. If the income then does not cover the upkeep, industry and research of all planets drop to the share that it covers; the income itself does not, so that the empire can recover. Ships can be scrapped without a refund.
- **Trade (decided):** A trade route is a purchase of industry for credits between a planet of each side. Nothing is created or lost: the seller builds more slowly, and the buyer's planet builds faster. Only the smaller of the offered and the wanted amount is traded. Bought industry only counts for construction on the receiving planet. All routes are managed in one trade window; In the galaxy view a route is a line between the two planets, with a ship that is only a picture.
- **Trade, current behaviour:** The owner sets how much each planet offers and at what price, in whole numbers from 1 to 10 credits per point; a planet cannot sell more than it produces. Neutral planets offer half of their industry and buy like computer opponents. Computer opponents offer all of it on idle planets and a quarter on busy ones, and buy for busy planets as long as their credits last. They leave half of a neutral planet's offer to others. A planet receives at most as much as it produces itself. A route pauses, without costs, while the receiving planet builds nothing, slows down when credits run short, and ends when the friendship ends or when either planet changes hands. Each faction has at most one route from a planet.
- **Research exchange (decided):** It works like trade, but between empires instead of planets: the seller researches more slowly, the buyer faster, and only the smaller of the offered and the wanted amount is traded. Bought research can be sold on. In the galaxy view an exchange is a line between the two homeworlds, in a different color from industry.
- **Research exchange, current behaviour:** It has a price of its own for the whole empire, with the same limits. A faction can offer what it produces and buys. Without a current technology it only receives what it sells on. Neutral factions offer half of their research. Computer opponents offer a quarter while they research and everything once they know all technologies. They buy as long as their credits last, but not from their own customers. An exchange ends with the friendship or when either side is defeated.
- **Prices (decided):** The seller names the price per point, and the buyer accepts it with the order. Reselling research at a higher price is a wanted strategy.
- **Prices, current behaviour:** A lower price counts at once. A higher one than the buyer has accepted pauses the route until the buyer accepts it. Neutral factions ask 1 credit, settlers and defenders 2 and conquerors 3; opponents with nothing left to research sell their research for 1. Computer opponents buy from the cheapest seller, pay at most 3 credits, and leave a seller that is undercut or becomes too dear.
- **Trade, open:** the default price, the limits and trade between players.
- **Prototype values:** scout 100 credits and 0.2 per second, colony ship 300 and 0.2, fighter 400 and 1, bomber 700 and 2, destroyer 800 and 2, battleship 1,500 and 3. Refinery 800 credits (8 industry, 14 energy used), Fusion Reactor 1,000 (25 energy), Research Centre 1,000 (8 research, 14 energy used), Large Starport 1,000 (12 energy used), Cannon Tower 500 (6 energy used), Shield Generator 800 (18 energy used). The Starport uses 6 energy.
- **Queues share the industry.** A planet's building queue and the queue of each of its Starports progress at the same time and split the planet's industry evenly. More Starports therefore build more ships in parallel, but not more in total.
- **Time is a resource.** Credits cannot speed up construction directly; only more industry on the planet makes it faster. The one way to get it for credits is to buy industry from another faction, at most as much as the planet produces itself.
- **Energy** is managed locally on each planet. Power buildings add energy and completed buildings use it. If demand exceeds supply, all output of the planet slows down in proportion (supply ÷ demand), but not its upkeep; no building is disabled, and a shortage does not prevent construction. **Decided:** Large buildings use so much energy that a planet needs power plants for them.
- **Replacing buildings (decided, 2027-01-02):** A stronger variant can be built directly over a weaker one, if there is room around it, so that a special site need not be cleared first: Windtrap by Fusion Reactor, Drilling Tower by Iron Mine or Refinery, Iron Mine by Refinery, Laboratory by Research Centre. The old building works until the new one is complete. The new one costs its full price.
- **Special sites (decided):** A building yields 50% more on a matching site and its normal output everywhere else. A site covers 3×3 tiles, so that every matching building fits. It only raises the output; there are still no raw materials.
  - **Ore vein**, in the mountains: Drilling Tower, Iron Mine, Refinery.
  - **Power source**, in water, lava or frozen water: Windtrap, Fusion Reactor.
  - **Crystal field**, on open land: Laboratory, Research Centre.
  - Mountains and liquids stay blocked. Only the matching building can be placed there, and only on a marked site; otherwise every shore would be a bonus. Crystal fields can be built over with anything.
  - The number of sites varies by chance. Homeworlds roll independently of each other, so that one player can start with more sites than another.

| Planet | Width of the surface | Sites |
|---|---|---|
| Small | below 20 tiles | 0 to 2 |
| Medium | 20 to 27 tiles | 0 to 3 |
| Large | 28 to 32 tiles | 2 to 5 |
| Homeworld | 32 tiles | 2 to 5 |

  - Each biome has kinds of its own. The table says how the kinds are spread on a homeworld with five; one with fewer lacks some of them. On other planets it says how likely each kind is, and a kind that is missing there never occurs:

| Biome | Ore veins | Power sources | Crystal fields |
|---|---|---|---|
| Thea | 2 | 2 | 1 |
| Desert | 2 | – | 3 |
| Vulcanic | 3 | 2 | – |
| Ice | 1 | 3 | 1 |

  - **Current behaviour:** While the player places a matching building, white corners mark the sites, and the building moves onto the site under the pointer. The info box of the building shows the bonus.
  - **Current behaviour:** A planet that is rich in industry, energy or research has at least one site of that kind and more sites within its range. Where a form lacks the mountain or liquid for a site, it gets a small one. Computer players use matching sites first and keep the others free.
  - **Current behaviour:** Crystal fields speed up the start. In matches between computer players the first Starport stood after 8.2 minutes on Desert, 8.9 on Ice, 9.2 on Thea and 9.5 on Vulcanic on average. **Decided:** This head start of Desert is wanted, because a small disadvantage in industry makes up for it (section 5).
- Planets differ in natural richness (industry and research, 80–140%) and in base energy, which multiply or support what the buildings do there.
- There are no Anno-style production chains, goods circulation or transport logistics.

**Open:** Balance of all numbers above; storage limits.

## 4. Galaxy and planets

### Galaxy
**Decided:**
- The game contains a galaxy with multiple planets.
- Ships travel through space between arbitrary positions; movement is not restricted to a fixed route graph.
- Planets are initially hidden from each player.
- A planet is discovered automatically when it enters the sensor/sight range of one of that player's ships.
- Discovery is player-specific; one player's discoveries are not automatically shared with another.

**Decided:** At match start a player sees only their homeworld; the rest of the galaxy lies in fog, which ships uncover as they move. Each Starport builds ships in a queue of its own.
- Any ship discovers planets and uncovers fog. The scout is simply the fastest and sees the farthest, which makes it the natural choice for exploring.
- A colony is founded by a colony ship, which is used up when it lands. If another faction gets there first, the ship survives and waits for new orders.

**Prototype behaviour:** Discovered planets stay known with their type, yields and current owner, and explored space stays clear. Fog covers the parts of a discovered planet that no ship has seen yet. Foreign ships are only visible within the sight of an own ship or planet.

**Proposed:** Planet details might be revealed progressively.

**Open:** Whether discovery reveals only a marker or also type/resources; whether old discoveries remain permanently known; what else sensors reveal.

**Decided:** The view opens in steps, so that the player focuses on the homeworld first. A match starts at the closest zoom level without a way to scroll away from the homeworld. The first Starport opens the second level and the minimap, both limited to 40% of the galaxy's width and height around the homeworld. The research of Deep Space Reconnaissance opens the galaxy view and lifts this limit. A message reports each step. This only limits the view, not the rules. Towers can be researched before that, so that nobody is defenceless at home.

**Rendering direction:** Galaxy, planets, and planetary surfaces share one continuous zoomable world. Close zoom reveals pixelated circular terrain; at a farther zoom level the tiles switch to one planet image. Buildings and surface tiles disappear as the camera pulls back, while planet images remain visible. Ships are visible at every zoom level; in the galaxy view, ships of a faction that are close to each other are shown as one ship with their number.

### Planet types and sizes
**Decided:**
- Planets have different types and different sizes.
- Initial biomes are Thea (Earth-like), Desert (Dune-like), Vulcanic, and Ice.
- **Not implemented yet:** A fifth, alien biome exists only on the central planet (section 8). It is never used for other planets and cannot be chosen as a home biome.
- Types can differ in environmental properties and available resources.
- Size is independent of type; planets of the same type need not be the same size.

### Prototype surface terrain types and transitions
**Decided for the first draft:**
- Every ground feature is represented by a terrain tile. Vegetation is not a separate surface overlay; scrub and oasis ground, if present, are terrain types.
- Thea uses grass, sand/beach, and water. Allowed adjacent pairs are grass–sand and sand–water; grass and water do not touch directly.
- Mountains stand on the most common ground of their biome: grass, dunes, basalt or snow. The rock of Desert is its mountains.
- Desert uses dunes, scrub, and rock, and quicksand. Allowed adjacent pairs are dunes–scrub, dunes–rock and dunes–quicksand; the others do not touch directly.
- Vulcanic uses basalt, ash, and lava. Allowed adjacent pairs are basalt–ash and basalt–lava; ash and lava do not touch directly. Bespoke Vulcanic art is deferred.
- Ice uses snow, bare ice, and frozen water. Allowed adjacent pairs are snow–bare ice and bare ice–frozen water; snow and frozen water do not touch directly.
- Each allowed terrain pair has its own complete-tile transition set. Missing artwork may use a temporary existing tile as a placeholder. Terrain graphics are baked into atlas tiles and rendered in the same single tile pass; runtime does not layer coast or vegetation graphics over terrain.

**Decided:** Every planet has an overall form, and chance only varies its details. All biomes share the same nine forms: continent, strait, islands, inland sea, coast, rivers, ridges, crater and volcano. The biome gives them their character: what fills the low ground, how much of it there is, how many mountains there are, and which special sites (section 3) are typical. Mountains form ranges instead of single spots. Mountains and liquids are blocked for buildings.

**Decided (2026-12-31):** On Desert the low ground is quicksand, so that the shared forms work there without water. It covers half as much as the water on Thea, blocks buildings like water and never holds a power source.

**Current behaviour:** The form sets the share of liquid, at most 36% of the surface apart from small lakes that are added for a power source. Ice has the most, Desert the least; Vulcanic has the most mountains, Ice the fewest. About half of a planet or more is always buildable, on homeworlds at least 60%. Small planets often have no mountains, unless they have an ore vein. The ground of all biomes is made from free photo textures, reduced to few shades; the mountains are ridges drawn by a script with a rock texture on them.

**Proposed:** Planet types are data/configuration where practical, describing visuals, environmental properties, terrain distribution, and possible resources.

**Proposed:** The alien biome is an ocean or crystal world.

**Open:** Terrain effects on movement/building/combat; relation between planet size and map dimensions; name, terrain types and special sites of the alien biome.

## 5. Species and factions
**Decided:**
- Each species is a playable faction.
- Each player controls a species; AI can control a species too.
- Each species has a characteristic home-planet type.
- **Not implemented yet:** The civilization of the central planet is a species of its own, with the alien biome as its home. It is the exception to the first two points: it is always controlled by the computer and cannot be chosen by a player or for a computer opponent.
- Each species has its own look for buildings and ships.
- Species differ in their tolerance/adaptation to planet types and in a small advantage and disadvantage in output (below).
- **Not implemented yet:** Further strengths that match their home biome. The table shows the agreed direction; numbers and exact effects are open.

| Species | Strengths (first draft) | Typical special sites on its biome (section 3) |
|---|---|---|
| Thea (Earth-like) | All-rounder; trade and diplomacy | Some of every kind |
| Desert (Dune-like) | Frugal; fast, so good scouts and early expansion | Mostly crystal fields for research, rocks for industry, no energy |
| Vulcanic | Industry and weapons | Mostly mountains for industry, lava for energy, no research |
| Ice | Research and energy | Mostly frozen water for energy, few mountains and crystal fields |

**Decided (2026-12-31):** Every species has a small advantage and a small disadvantage.

**Decided and implemented (2026-12-31):** Factors for the output of all buildings on every planet of a species, on top of tolerance and richness. Special sites are the other half of the balance: Desert has its advantage and Vulcanic its disadvantage there, because of the crystal fields. Income from trade is not affected. The start screen shows the factors for the chosen home biome.

| Species | Advantage | Disadvantage |
|---|---|---|
| Thea | Credits +10% | Research −5% |
| Desert | Research, from its crystal fields | Industry −10% |
| Vulcanic | Industry +10% | Research, without crystal fields |
| Ice | Research +10% | Industry −5% |

The values come from matches between four computer players, 80 for each column. Average number of planets:

| Species | Settlers, 30 min, before | after | Conquerors, 60 min, before | after |
|---|---|---|---|---|
| Thea | 7.0 | 6.7 | 6.9 | 8.0 |
| Desert | 9.7 | 8.2 | 9.3 | 7.3 |
| Vulcanic | 6.2 | 7.5 | 6.6 | 8.1 |
| Ice | 7.0 | 7.6 | 6.9 | 6.5 |

The species are closer together with both profiles, but not equal. People play differently, so this only shows a tendency.

**Proposed:** "Frugal" for the desert species means that its buildings use less energy.

A **species** defines faction characteristics. A **player/controller** makes decisions and may be human or AI; do not conflate the two.

**Decided for the first version:** Three tolerance levels multiply all building output on a planet: ideal (100%, the home biome), suitable (80%) and harsh (60%). Thea–Desert, Thea–Ice and Desert–Vulcanic suit each other; all other pairs are harsh. No biome is uninhabitable. These levels cover the four initial biomes only.

**Open:** How well the other species cope with the alien biome, and the central civilization with the four initial ones once it expands; numbers and effects of further strengths; further tolerance effects; possible technology/building/terraforming effects.

## 6. Starting conditions
**Decided:** Every species/player starts on its own home planet and explores the galaxy from there.

**Current behaviour:** Each faction starts with a command centre and credits, without ships; the start screen offers 500, 1,000 or 2,500 credits. The homeworld is fully visible. All homeworlds have the same size, base energy and natural richness, but each has a surface of its own with two to five special sites (section 3).

**Proposed:** The starting setup may include a small base, initial resources, and a limited number of ships.

**Open:** Exact starting buildings, units, and resources; whether the home planet is fully known/settled at match start.

## 7. Exploration and visibility
**Decided:** Planets are hidden until discovered automatically by a ship entering sensor range. Sensor range can belong to a ship and could later vary by ship type or technology.

**Current behaviour:** See section 4. Each type of ship has a sensor range of its own, planets see beyond their rim, and Enhanced Radar extends that.

**Open:** Whether what discovery and sensors reveal stays as it is; whether knowledge can become stale.

## 8. Combat and victory
**Decided:** Combat and military expansion are central. Ships and fleets are important. A match offers several ways to win; besides conquest these are research and diplomacy. Diplomacy alone does not win: it prepares a victory that still has to be won with ships. Trade is a strategy, not a way to win. In the end one faction wins alone.

**Decided, not implemented yet:** The planet in the middle of the galaxy is the common goal. It is reserved for a strong civilization of its own with an alien biome; no player, computer opponent or neutral faction starts there. This civilization is passive for about the first 30 minutes, then sends out scouts, and expands by force towards the end of the match. Its details are still to be discussed.

**Current behaviour:** Only conquest is implemented. **Proposed:** The research victory (completing one very expensive final project) comes next, and diplomacy last.

**Decided (2027-01-02):** Ranges between buildings and ships, and the area in which a planet repairs ships, lie on the tilted surface. On the screen they are ellipses: full range to the sides, half of it upwards and downwards. Ships measure the distance to other ships evenly in all directions.

**Current behaviour:** A warship fires by itself at ships in range that belong to factions it is at war with, first at the type it is strong against, then at the nearest. A ship it was ordered to attack comes before all others and is pursued until it is destroyed or out of sight. Scouts and colony ships are unarmed. Who is at war with whom depends on diplomacy (section 9): before a war, ships and defences only fire on an order.

**Prototype behaviour:** A Repair Station repairs its owner's ships while they are over the planet, and the buildings on it, 4 hit points per second in total for 2 credits each. It needs no order, slows down without enough energy and stops when the credits run out. It comes with the Warships technology.

**Decided:** The command centre repairs ships as well, but very slowly and independent of the planet's industry. **Prototype behaviour:** 0.5 hit points per second, shared by all damaged ships over the planet, at the same price. It does not repair buildings by itself.

**Decided:** The player can have damaged buildings repaired for credits, with a button next to the demolish button. **Prototype behaviour:** It works on every own building, also without a Repair Station, and takes time: 2 hit points per second for each chosen building, at 2 credits each, whatever the planet's industry and energy. It pauses without credits, ends when the building is intact, and can be stopped. Computer players use it too: defences first, and only with enough credits for the next minute of the repair.

**Decided:** Planets are conquered by warships and a colony ship, without ground troops. The warships destroy the command centre and all defences; the planet then belongs to nobody. Whoever lands a colony ship first, which may be a third faction, founds a new command centre and takes over the remaining buildings.

**Decided, not implemented yet:** Ground troops only defend. There are a few types that stay on their planet, cost somewhat less than towers and cannot cross buildings. Each is strong against one type of warship and weak against another.

**Current behaviour:** In a war, warships fire at defences in range by themselves, but at a command centre only on an order. An order against the whole planet reaches it after the last defence has fallen. A planet without a command centre cannot build; its towers hold it until they are destroyed as well, and its owner can send a colony ship to restore it. One Rocket Tower beats one fighter, two fighters beat one tower.

**Decided:** Zoomed in, the player chooses what ships attack: every building and every ship can be attacked on its own. **Current behaviour:** Ships that have destroyed their target go on by themselves to the next enemy ship or defensive building in weapon range. Harmless buildings and command centres are only attacked on order. In the galaxy view an order still concerns the whole planet, defences first. Buildings that are destroyed are lost, together with the ships that a Starport was building. **Decided:** They leave a ruin that has no effect and disappears when something new is placed on it.

**Decided:** The command centre defends itself with a weak gun, without any technology. **Prototype behaviour:** A lone command centre falls to a single fighter, which loses most of its hull.

**Decided:** A faction is defeated once it has neither planets nor colony ships. The last faction left wins the match.

**Prototype behaviour:** A defeated faction loses its other ships at once, because it could never settle again. The player may keep playing after a victory and keep watching after a defeat. A match without opponents does not end.

**Decided:** Battleships come from a large spaceport, a building of its own. **Current behaviour:** It is unlocked by Heavy weapons. A battleship beats a single Rocket Tower or Cannon Tower; a fighter loses to a Cannon Tower. A Shield Generator keeps 40% of the damage from its planet's buildings. It weakens with the planet's energy and funding, and only the strongest shield of a planet counts.

**Decided:** Fighters beat bombers, bombers beat battleships, battleships beat destroyers, and destroyers beat fighters, so a good fleet is mixed. Fighters come from the small spaceport, the other three from the large one. **Current behaviour:** A ship does three times the damage to the type it beats. With the same upkeep, the stronger type wins. Bombers do double damage to buildings and destroyers half.

**Open:** Further weapons, defences and ship roles; the precise research and diplomatic victory conditions; whether taking the central planet wins at once.

## 9. AI and multiplayer
**Decided:**
- Multiplayer with friends is the intended heart of the finished game.
- **Decided:** Only single player matches can be saved and loaded. Multiplayer matches are not meant to be saved or restored.
- The first target remains single-player with a simple AI, both as opponent and for neutral planets, if a basic AI proves feasible.
- A rule-based AI is sufficient initially; it need not be strategically sophisticated.
- **Decided:** Opponents have different profiles. A **settler** expands peacefully until it is attacked, a **defender** grows slowly but builds heavy defences, and a **conqueror** lets its fleet grow with its income. Profiles change decisions, never the rules or the output.
- **Decided:** The start screen has a difficulty for all opponents. Like the profiles it only changes decisions. **Current behaviour:** Normal is the behaviour described here. Easy opponents found at most one colony per eight minutes of the match, start no war in the first 30 minutes unless they are attacked, have half the fleet and do not react to the fleets of others. Hard ones have one and a half times the fleet and react one and a half times as strongly. Neutral planets are not affected.
- **Decided:** Computer opponents react to the fleets of their rivals, but only to ships they have actually seen, only with part of their fleet, and they forget. **Current behaviour:** They remember a warship for three minutes after it was last in sight. A settler shifts 15% of its planned fleet towards the counters, a defender 30%, a conqueror 50%; the rest stays mixed.
- **Decided:** Neutral planets have a profile of their own: they do not expand, are not aggressive and only modestly defended. All factions can trade with them.
- **Prototype behaviour:** Every neutral planet is a faction of its own with the species of its biome. It is friendly to everyone who does not attack it, does not count for victory, and can be conquered like any other planet. Computer opponents leave neutral planets alone.
- **Decided:** Neutral planets keep developing during the whole match. How fast is rolled at match start, from slow to ridiculously slow.
- **Current behaviour:** They follow a short first plan like everyone else. From minute 15 on, each adds one building per interval, which the seed rolls between 4 and 20 minutes: laboratories, trading posts, Drilling Towers and now and then a Rocket Tower. Destroyed buildings are replaced at once.
- **Prototype behaviour:** A settler treats a faction as an enemy for the rest of the match once that faction has fired on one of its buildings or, on orders, at one of its ships. It then arms and raids like a conqueror, but only against its attackers. Guns that fire by themselves at a passing ship start no war.
- Multiplayer is implemented after the core game loop works. Until then, all game actions go through commands that carry the acting player, for humans and AI alike.

**Proposed:** One player hosts and runs the simulation; the others send commands and receive the results.

Multiplayer is not assumed to be easier than AI: networking, synchronization, authority, latency, and disconnect handling add complexity. Keep future options in mind without designing the prototype around speculative multiplayer requirements.

### Diplomacy

- **Decided:** When two factions meet, each chooses an attitude: friendly, neutral or hostile. The match goes on meanwhile. The worse attitude applies. Trade needs both to be friendly and at least one to have discovered a planet of the other, so that neutral factions, which never explore, can buy too. There are no formal alliances.
- **Decided:** Until both have chosen neutral or better, either may attack at once. After that, a war is declared with a warning period in which nobody can attack. A war ends when one side accepts the other's peace offer, which can give or demand credits; then both are neutral.
- **Current behaviour:** Factions meet when one discovers a planet of the other or sees one of its ships. Before a war, ships and defences only fire on an order, and the first hit starts the war. The warning takes 30 seconds and cannot be withdrawn. **Decided:** Credits offered for peace are set aside at once and returned if the offer is declined, replaced or no longer needed. Demanded credits are paid when the offer is accepted.
- **Current behaviour of computer opponents:** The seed gives each an aggression from 0 to 1, within the range of its profile. Conquerors always seek war, defenders sometimes, settlers never; nobody is hostile to neutral planets by choice. Peaceful ones offer peace after three minutes of war. Aggressive ones want credits for peace, up to 1,400, and break it after ten minutes; peaceful ones even pay a little themselves. Whoever declines an offer names the price it would accept.
- **Decided:** Computer opponents can handle several wars: they defend their own planets first, start no new war while they are in one, and make peace more easily with several enemies. **Current behaviour:** Every further enemy lowers the price for peace by 400 credits. After three minutes of war they offer peace to all but their main enemy, the owner of the nearest known enemy planet, and pay up to what that side has asked for if they can spare it. A third of the fleet does not raid meanwhile. Wars with neutral planets do not count.
- **Open:** Whether the warning period becomes a setting and how long it should be; whether players can see an opponent's aggression.

## 10. Scope of the first milestone
**Decided:** The first milestone is a small, playable single-player game; multiplayer is built on the same code afterwards. A milestone limits the features, never the quality of the code.

**Current behaviour:** The core loop is complete: four species and biomes, a simple economy, trade, diplomacy, research, exploration, colonization, combat, conquest and computer opponents. `CLAUDE.md` lists what is still missing and the next steps.

## 11. Technology tree
**Decided:** Research unlocks technologies, and these unlock new buildings and ships.

**Current behaviour:** There is one tree, without a separate build tree. The player picks one technology at a time and the empire's research flows into it; switching keeps the progress. **Decided:** Research cannot be saved up: while nothing is picked it is lost, and so is any surplus when a technology is completed. All technologies in the table are implemented except Colonization, Adaptation and the final project. Power, basic industry, trading post and laboratory are available from the start, so the player can choose a direction immediately.

The table describes what a technology is for. The concrete buildings and ships are decided when they are designed.

| Technology | Research | Requires | Purpose |
|---|---|---|---|
| Mining | 300 | – | Better industry building |
| Rocketry | 900 | Mining | First planetary defence: Rocket Tower |
| Spaceflight | 1,800 | Rocketry | **Spaceport** and scout |
| Deep space reconnaissance | 1,200 | Spaceflight | Galaxy view, the farthest zoom level |
| Enhanced radar | 1,500 | Spaceflight | Planets see a third farther beyond their rim, so that approaching ships are noticed earlier |
| Colonization | open | Spaceflight | Colony ship |
| Warships | 3,000 | Spaceflight | Fighter and Repair Station |
| Heavy weapons | 5,000 | Warships | Large Starport with bomber, destroyer and battleship, Cannon Tower, Shield Generator |
| Advanced science | 1,200 | – | Research Centre, a better laboratory |
| Heavy industry | 1,500 | Mining | Refinery and Fusion Reactor |
| Adaptation | open | Colonization | Better output on suitable and harsh planets |
| Final project | open | several | Research victory |

The path to the spaceport costs 3,000 research and the spaceport 1,500 industry. Simulated with an earlier version of the buildings:

| Opening | Spaceflight | Spaceport built |
|---|---|---|
| 1 laboratory, rest economy | 16.9 min | about 17 min, if a site is still free |
| 5 laboratories, mixed | 5.5 min | about 6 min |
| 10 laboratories, little industry | 4.2 min | about 6 min |
| Up to 20 laboratories | 4.2 min | about 7 min |

In matches between computer players, simulated on 2026-12-31 with special sites, the first Starport stood after about 8 to 10 minutes and the first colony after 10 to 12, depending on the biome (section 3).

**Prototype behaviour:** The colony ship is already available with Spaceflight, until Colonization exists as a technology.

**Open:** All costs.

## 12. Deferred features
Do not treat these as requirements of the first milestone unless explicitly brought back into scope: multiplayer (planned next, section 9); complex production chains/logistics; sophisticated AI; diplomacy beyond section 9, such as formal alliances; terraforming; complex intelligence systems; realistic ship physics.
