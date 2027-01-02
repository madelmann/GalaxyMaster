# Galaxy Master 0.1

A space-based real-time strategy game inspired by Anno 1602, with more weight on exploration, expansion, fleets and combat than on trade and production chains. It is a rewrite in C++20 and SDL3 of an older Delphi project.

![The homeworld with its buildings, special sites, the build menu and the minimap](docs/screenshots/homeworld.png)

## Status

The first milestone, a playable single-player game against the computer, is in progress. A match can be played from the first building to victory by conquest. Balancing is not finished, and multiplayer, planned as the heart of the game, has not been started.

**Playable today**

- Galaxies in three sizes with four planet biomes, nine surface forms and special sites
- Four species, each with a small advantage and disadvantage
- Buildings, energy, industry, credits and research with nine technologies
- Exploration with fog of war, colonization and six types of ships
- Combat with counters among the warships, and conquest of planets
- Diplomacy, trade, neutral planets and up to three computer opponents
- Saving and loading

**Still to come**

- A central planet with its own civilization, the common goal of a match
- More character for each faction, such as strengths in war, speed or diplomacy
- Ground troops for defence
- Research victory and a diplomatic path
- Multiplayer

The game rules and ideas are described in [GAME_DESIGN.md](GAME_DESIGN.md), the technical decisions in [ARCHITECTURE.md](ARCHITECTURE.md).

## Screenshots

| Galaxy view | Attack on an enemy colony |
|---|---|
| ![Galaxy view with colonies, fleets and the output of each own planet](docs/screenshots/galaxy.png) | ![Fighters attacking a colony on an ice planet](docs/screenshots/battle.png) |
| **Research** | **Diplomacy** |
| ![Research window with the technologies](docs/screenshots/research.png) | ![Diplomacy window with the factions met so far](docs/screenshots/diplomacy.png) |

<p align="center">
  <img src="docs/screenshots/start-screen.png" width="60%" alt="Start screen with the match settings">
</p>

The screenshots were taken on 2026-12-31. In them, the computer also plays the human side.

## Features in detail

- Procedurally generated 2D galaxy in three sizes, with a deterministic seed.
- Four planet biomes: Thea, Desert, Vulcanic and Ice, each with a matching image, random size and resources. Their surfaces share nine forms such as islands, rivers or a crater, filled with water, quicksand, lava or ice, and have mountains; mountains and liquids cannot be built on.
- Start screen with match settings; a running match is paused there and can be continued.
- One player faction and up to three AI factions, each with a homeworld matching its species' biome.
- Buildings alone decide what a planet produces: industry, research, credits or energy. On a matching special site they yield 50% more: industry buildings on an ore vein in the mountains, power plants on a power source in the liquid, laboratories on a crystal field. While you place such a building, white corners mark the sites, and it moves onto the site under the pointer.
- Empire-wide credits and research; industry and energy stay on their planet.
- Buildings cost local industry to build and credits as upkeep. Ships also have a price in credits, paid with the order and refunded if it is cancelled: 100 for a scout, 300 for a colony ship, 400 for a fighter, 700 for a bomber, 800 for a destroyer and 1,500 for a battleship; their upkeep is 0.2, 0.2, 1, 2, 2 and 3 credits per second. The large buildings have a price as well: 800 for a Refinery, 1,000 for a Fusion Reactor, a Research Centre or a Large Starport, 500 for a Cannon Tower and 800 for a Shield Generator. Each planet has a build queue of up to five orders; only more industry makes construction faster.
- There is no debt. Without credits nothing new can be ordered, and if the income does not cover the upkeep, industry and research drop in proportion.
- Completed buildings use energy. When a planet runs short, all its output slows down in proportion. Large buildings need the output of several Windtraps or of a Fusion Reactor.
- Research: one technology at a time. Mining unlocks the Iron Mine; Rocketry unlocks the Rocket Tower, a defence you can build before your first Starport, and leads to Spaceflight, which unlocks the Starport. Advanced Science unlocks the Research Centre, and Heavy Industry the Refinery and the Fusion Reactor. These three produce far more than the small buildings on the same ground, but the Research Centre and the Refinery use a lot of energy.
- Heavy Weapons, which follows Warships, unlocks the Large Starport, the only place that builds bombers, destroyers and battleships. It also unlocks two new defences. The Cannon Tower hits twice as hard as a Rocket Tower at a shorter range, and the Shield Generator keeps 40% of the damage from all buildings of its planet, less if energy or credits run short. Several shields on a planet do not add up.
- Every warship has a counter: fighters beat bombers, bombers beat battleships, battleships beat destroyers and destroyers beat fighters. A ship does three times the damage to the type it beats and fires at it first. Bombers also do double damage to buildings, destroyers only half.
- Buildings can be demolished without a refund, except the Command Centre. In the same mode, a click on an own ship scraps it, which ends its upkeep.
- Neutral planets (2, 3 or 5, depending on the galaxy size) develop on their own, each at its own slow pace, but never expand, build ships or start a fight. They only fight whoever is at war with them, and do not count for victory. Once you are friends, you can trade with them; they buy industry while they build something, and research.
- Friendly factions trade industry and research for credits. Computer opponents sell what they do not need and buy from you, from neutral planets and from each other. Every seller sets its own price, and computer opponents buy from the cheapest one.
- Opponents play differently: settlers expand and prefer peace, defenders fortify every planet before founding the next colony and never raid, conquerors seek war with everyone except neutral planets, but start only one at a time, and attack with a fleet that grows with their income. Part of their new warships answers the ships of yours that they have seen in the last three minutes; settlers hardly react, conquerors most. With several enemies they ask less for peace, offer it to all but their main enemy and keep a third of the fleet at home. Warships near their own planets are always their first target. The difficulty on the start screen sets how early they start wars, how large their fleets are and how strongly they react; easy opponents also expand slowly. It never changes the rules or what their buildings produce. The start screen also sets their behaviour; by default they are mixed, depending on the seed.
- Simple rule-based AI that researches, develops its homeworld and colonies with fixed build orders and replaces destroyed buildings. It buys large buildings with the credits it can spare.
- Colonization of discovered, unowned planets with colony ships built at a Starport. The ship founds the colony when it arrives and is used up; founding itself costs no credits.
- Repairs: a Repair Station (unlocked by Warships) restores your damaged ships over its planet and the buildings on it, for 2 credits per hit point. The Command Centre repairs ships over its planet too, but very slowly and no faster with more industry. Ships beside the planet are not repaired. Any damaged building of yours can also be repaired by hand with the Repair button, without a station and for the same price; this takes time and pauses while you have no credits.
- When you meet a faction, you choose to be friendly, neutral or hostile. The worse attitude of both sides applies. Once relations are settled, a war has to be declared 30 seconds ahead; it ends when one side accepts the other's peace offer, which can include credits.
- Destroyed ships and buildings explode. A destroyed building leaves a ruin, which does not block the ground and disappears when something new is placed on it.
- The Command Centre fires at rival ships that come close, but far more weakly than a Rocket Tower.
- Every ship, and every damaged building, shows its hit points as a bar: green above half, red below, and blue for ships under repair and buildings with a repair order.
- Victory and defeat: a faction without planets and colony ships is defeated, and the last one left wins. A window announces the result; afterwards you can keep playing or watching. A match without opponents does not end.
- Exploration: a match starts with only the homeworld visible. Ships lift the fog and discover the planets that come within their sensor range. Every ship can do this; scouts are the fastest and see the farthest.
- In the galaxy view, ships close to each other are shown as one ship with their number and shared hull. A click selects the whole group; zoomed in, every ship is visible.
- A minimap of the explored galaxy, shown at every zoom level once your first Starport of either size is finished.
- The view opens step by step: a match starts at the closest zoom, and scrolling ends at the edge of your homeworld. The first Starport opens the second zoom level and the minimap; both cover 40% of the galaxy's width and height around your homeworld. Deep Space Reconnaissance, which follows Spaceflight, opens the galaxy view and the whole galaxy. A message reports each step.
- Your planets see 40 units beyond their rim. Enhanced Radar, which also follows Spaceflight, extends that by a third, so that you notice approaching ships earlier.
- Camera panning and zooming.
- The Command Centre is placed automatically at game start, on a site with much room that differs from planet to planet.
- Continuous zoom from the galaxy overview into the homeworld's circular, tile-based surface.
- Calm space music that changes as rarely as possible: whole pieces with a short pause in between, and others during longer battles of your ships and planets. Afterwards the calm piece goes on where it was. Victory and defeat have a short melody.
- Ships answer your orders by radio. Each type has its own speakers and lines, a ship keeps its voice, and of a group one leads while one other, or two from six ships on, joins in quietly at almost the same time.
- Every weapon has its own sound, and explosions sound larger for large ships and buildings. You hear what you see: from its side of the screen, and quieter from farther away.
- Simulation update is time-based and separate from rendering.

Every generated planet receives a deterministic prototype surface from its biome, galaxy seed, and radius. Planet sizes use proportionally sized square maps, so smaller planets have fewer buildable and navigable surface cells while retaining the same close-up tile scale. Planet surfaces share the galaxy camera and renderer. Tiles stay hidden at the galaxy overview. The biome image begins crossfading into tiles at 47% of the Level 2 zoom; tiles are fully visible at Level 2. Zooming back out reveals the image in reverse. Buildings fade in during the first third of this transition. The command centre has a 3×3 footprint; footprint cells are defined independently of a sprite’s visual size. Placement previews show green footprint tiles when valid and red when blocked or off-planet; zooming out to the galaxy view ends placement.

Known gaps:

- Barracks are defined but not offered in the build menu.
- The technology tree is still small; the rest of the tree is a draft in `GAME_DESIGN.md`.
- Ships steer around obstacles as they meet them, without planning a path ahead, and six types of ships exist. The AI explores, colonizes, defends itself and raids nearby planets with them, but builds ships only at its homeworld.
- Conquest is the only way to win so far; there is no multiplayer.

The initial galaxy setup is chosen on the start screen and turned into a match by `createMatchSetup` (`src/core/MatchSetup.cpp`): small (17 planets), medium (33) or large (57), the player's home biome, zero to three opponents, their behaviour and difficulty, starting credits and the seed. The same settings always create the same galaxy. Opponents have other home biomes and start as far apart as possible, and every homeworld has at least 60% land. All surface tiles live in one complete-tile atlas for each biome. It contains 47 neighborhood shapes each for liquids, cover such as grass or snow, and mountains. The renderer makes one pass over the map and draws each tile once with the same opacity. Rebuild the atlases after changing source artwork with `python3 tools/generate_planet_surface_atlas.py` (requires Pillow).

Planet surface grids support square sizes from **1×1 to 32×32 tiles**. Generated maps scale with planet radius relative to the 32×32 homeworld; forms and terrain are deterministic from the galaxy seed and planet ID. The legacy 48×48 loader remains available for importing old data. Zoom mode is set in `data/config.ini`: `continuous` zooms freely around the cursor, while `stepped` uses three levels—Level 1 at 100% tile size (64 px), Level 2 at 16 px per tile, and Level 3, the galaxy view, with a homeworld 100 px wide. Levels 2 and 3 can be changed there with `zoom_level2_tile_pixels` and `zoom_level3_planet_pixels`. Stepped transitions take one second, and further wheel input is ignored until the current transition is 75% complete. The image-to-tile blend fades the planet image and complete surface tiles with complementary opacity.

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

SDL3's own build may require the development packages for your platform. On a minimal Ubuntu installation, install the X11/Wayland, audio and input development libraries recommended by the SDL3 documentation. For a window that can be moved, the X11 packages are needed, or `libdecor-0-dev` on Wayland: `sudo apt install libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libdecor-0-dev`. For sound, SDL needs the packages of at least one sound system: `sudo apt install libasound2-dev libpulse-dev libpipewire-0.3-dev`. Without them the game stays silent and says so in the terminal. After installing them, delete the build folder, so that SDL is configured again.

## Build

From the project directory:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 1
./build/galaxy-master
```

The game finds its `data` folder next to the program or in a folder above it, so it can be started from anywhere without copying the binary.

The first CMake configure downloads SDL3 from its official Git repository, so an internet connection is required once. The SDL3 source is built as part of this project. The supplied JPEG biome images are converted to color-key BMPs for SDL_LoadBMP with `python3 tools/convert_planet_jpegs.py` (requires Pillow).

### Windows and macOS

The code uses only standard C++20, SDL3 and the files `stb_truetype.h` and `stb_vorbis.c`, which are part of the repository. On Windows, build with Visual Studio 2022 (workload "Desktop development with C++"), which generates several configurations in one build folder:

```bash
cmake -S . -B build
cmake --build build --config Release
build\Release\galaxy-master.exe
ctest --test-dir build -C Release --output-on-failure
```

On macOS, install the Xcode command line tools and CMake, then use the same commands as on Linux. Git is needed on every platform, because CMake downloads SDL3 with it.

## Tests

```bash
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests check the game rules, economy, research, AI, input handling and terrain without opening a window. `./build/galaxy-tests economy` runs a single area.

## Controls

- `Ctrl` + `0`–`9`: store the selected ships as a group. A ship is in one group at most, so it leaves its previous one. `0`–`9`: select that group and move the view to it. Ships show the numbers of their groups in yellow at their lower left. Groups are saved with the match
- `.` and `,`: select your next or previous planet and move the view to it
- Top bar: credits, income per second and research points
- Menu button (middle of the top bar): pause and open the start screen, like Escape
- Research button (top right): open the research window and pick a technology; a click elsewhere, right click or Escape closes it
- Repair button: then left click your damaged buildings (zoom Level 2 or closer); another click on a building stops its repair. Buildings under repair have a blue hit point bar
- Demolish button: then left click one of your buildings (zoom Level 2 or closer); unfinished ones can be removed the same way
- Fully zoomed out: each of your planets shows its credits, industry, research and energy (used/available)
- Bottom left: details of the selected building, or the selected planet's production, its current construction and the next one in the queue, each with an x button to cancel it (no figures for rival planets)
- A progress bar on the building under construction shows how far it is
- A selected Command Centre or defence tower shows the range of its weapons as a red circle; so does a tower while you place it
- Select the Command Centre to construct buildings on its planet, or a Starport to build ships. Only what you have researched is offered; the research window shows what each technology unlocks. Hover over a button for details
- Left click: select a planet, or one of your buildings to see what it produces and uses (zoom Level 2 or closer); a click on empty space clears the selection; with a button active, place the selected building (zoom Level 2 or closer)
- Completed buildings of a settled planet have blinking lamps and glowing parts
- Flying ships leave a glow behind their engines
- Smoke rises from ruins and from buildings that have lost a quarter of their hull or more; badly damaged ones also glow
- A stronger variant can be built over a weaker one: Fusion Reactor over Windtrap, Iron Mine over Drilling Tower, Refinery over either of them, Research Centre over Laboratory. Choose it and click the old building; there has to be enough free room around it. The old one keeps working until the new one is complete, and there is no refund for it
- Right click: cancel building placement; on an unfinished building, cancel it and lose its progress (zoom Level 2 or closer)
- Select a Starport and click a button to build a scout, a colony ship or, once researched, a fighter; a Large Starport builds bombers, destroyers and battleships. Each Starport has its own queue of up to five ships, shown in the info box with **x** buttons to cancel; all queues of a planet share its industry evenly. New ships appear beside their Starport. Left click a ship to select it, or drag a box with the left button to select several; hold Shift to add ships to the selection, or to remove selected ones. Then right click to send them; this works at every zoom level. Each ship of a group gets its own place around the destination
- With a colony ship selected, right click a discovered free planet to found a colony there. Buildings left on a conquered planet then become yours
- Warships fire by themselves at ships in range of factions you are at war with. With one selected, right click a rival ship to pursue and attack it. While relations are unsettled, an attack needs Ctrl + right click and starts a war; after that, war has to be declared first. In the galaxy view, right click a rival planet to attack it as a whole: the warships destroy its Rocket Towers first, then its Command Centre, after which nobody owns the planet. Zoomed in, you pick the target yourself: right click any building to destroy it, marked by a red frame. Afterwards the ships go on by themselves to the next enemy ship or defence in range; a click on the ground just sends the ships there. They have to fly close to a building to hit it. A bar above ships, Command Centres, Rocket Towers and damaged buildings shows their remaining hull
- Left click on the minimap, or hold and drag: move the camera there. Right click with ships selected: send them there, without attacking or colonizing
- `F5`: save the running match as the quicksave, replacing the last one without asking. A message confirms it. Once a match is decided, `F5` no longer saves
- `F9`: load the quicksave. The running match gets lost, so press `F9` again while the message asks for it; a decided match needs no second press. The start screen can load the quicksave, too
- `R`: open or close the research window
- `T` or the Trade button: open or close the trade window. The **Buy** page lists the planets of your friends that sell industry, and every friend that sells research. You can buy from and sell to every friend of which you have discovered a planet; it is also enough if the friend has discovered one of yours. With **+** and **-** you set how much industry per second you want to buy, with **<** and **>** which of your planets gets it. The bought industry speeds up construction there; you pay the seller's price per point, and only while that planet builds something. If the seller raises the price, your purchase pauses until you accept the new price with **+**. Bought research goes to your whole empire, and you only pay for it while you research something or sell it on. A neutral planet sells half of its industry and of its research, and a planet can receive as much as it produces itself. Selecting a neutral planet also offers a button that opens the window
- The **Sell** page of the trade window lists your own planets and your research. Set with **+** and **-** how much per second you offer to your friends, and your price from 1 to 10 credits per point. Sold industry is missing for construction on that planet, sold research for your own technology, but what you do not use costs you nothing
- `F` or the Diplomacy button: open or close the diplomacy window, with every faction you have met. Choose your attitude there, or offer peace during a war; **+** gives credits, **-** demands them. Credits you offer are taken from your account at once and returned if the offer is declined. An opponent that declines names its price; it shows in the window and in a message. Hostile needs a second click
- Messages on the left report first contacts, peace offers, wars and your trade: a price that has risen, too few credits for your purchases, and new buyers. They also report fighting, for a few seconds each: enemy warships that one of your planets sees, and buildings of yours that are attacked or destroyed. A long attack on a planet is reported once. The match goes on meanwhile. Click a message to close it; one about fighting also moves the view there, and one about trade also opens the matching page of the trade window
- On the map, factions at war with you are red, friends blue and all others yellow
- In the galaxy view, lines show your purchases and sales, grey while they pause. The small ships on them are only a picture and cannot be attacked
- Mouse wheel: zoom around the cursor; in `stepped` mode one level at a time, with one-second transitions
- WASD, arrow keys, or the pointer at a window edge: move the camera, up to the outermost planets. With Shift held, the keys move it twice as fast. At the very top edge it scrolls above the buttons of the top bar, too. After the window changes size, edge scrolling starts once the pointer has been away from the edges
- The mouse cursor shows what a click would do: gold over anything clickable, plus building, colonizing, attacking, demolishing, blocked, ship orders, and scrolling. Its images are in `data/Images/Cursors` (32×32, magenta is transparent) and can be replaced; `python3 tools/generate_cursors.py` restores the originals (requires Pillow)
- For testing, set `debug_mode=yes` in `data/config.ini`. This alone changes nothing; it only allows the shortcuts below it, each with its own setting: `debug_instant_buildings`, `debug_instant_ships`, `debug_instant_research` and `debug_free_orders`. They only help you, not the AI. With debug mode on, the options have a tab for them and for the speed of the match, and `F1`, `F2` and `F3` set it to 1x, 4x and 8x. This will be removed later
- Video tab of the options, or Alt+Enter: switch between fullscreen and window. In fullscreen the pointer stays on the game's screen. Set `fullscreen=yes` in `data/config.ini` to start that way
- Home: return camera to the starting area
- Escape: end the current action or close the research window; otherwise pause and open the start screen, where Escape returns to the match
- On Linux the game runs through X11 if possible, also on a Wayland desktop, because the window would have no frame on some of them otherwise. Set the environment variable `SDL_VIDEO_DRIVER=wayland` to change that
- **Options** on the start screen: tabs for gameplay, audio, video and controls, and one for the testing shortcuts if `debug_mode=yes` is set in `data/config.ini`. Entries marked SOON are placeholders. Changes apply at once. Together with the choices on the start screen, apart from the seed, they are kept in `GalaxyMaster/settings.ini` in the user's data folder, on Linux `~/.local/share`. Only what differs from `data/config.ini` is written there, and it takes precedence. Click a key to change it, right click to remove it; the keys named here are the usual ones
- **Save** and **Load** on the start screen: five slots for your own saves. Overwriting a slot, or loading while a match is running, needs a second click. The game also writes an autosave every five minutes and when you quit; there is one for all matches, and the same goes for the quicksave (`F5`). The files are in `GalaxyMaster/saves` in the user's data folder, on Linux `~/.local/share`. Saves from newer versions of the save format, or from before version 8, cannot be loaded

## Project structure

```text
src/
  core/        Game loop, world state, match setup, game commands, economy and game rules
  ai/          Rule-based AI
  audio/       Music, sounds of weapons and explosions, mixing
  world/       Galaxy, planet maps, building definitions and placement, species and faction data
  navigation/  Continuous movement prototype
  render/      SDL3 rendering, interface drawing and camera
  input/       Mouse and keyboard handling, view commands
  ui/          Interface layout and hit-testing
tests/         Checks of everything that works without a window
```

## Interface graphics

- The font is [Oxanium](https://github.com/sevmeyer/oxanium) SemiBold, licensed under the SIL Open Font License, see `data/Fonts/OFL.txt`. `stb_truetype.h` by Sean Barrett (public domain or MIT) in `third_party/stb` reads it.
- The icons are from [Lucide](https://lucide.dev), licensed under the ISC licence, see `LICENSE.txt` in `data/Images/Interface/Icons`. `python3 tools/generate_interface_icons.py` (requires Pillow and `rsvg-convert`) makes `Icons.bmp` from them.
- The game draws panels, windows and buttons itself. Their colours and the text sizes are in `src/render/InterfaceStyle.hpp`.

## Sounds and music

The music comes from the free space game [Pioneer](https://pioneerspacesim.net), by Emajogi, s20dan and WKFO (Arda Güler); "Mars" is by Gustav Holst, arranged by s20dan. Its licence is [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/), so the credit has to stay. The effects are public domain (CC0): most from [game-audio-by-genre](https://github.com/zaffre001/game-audio-by-genre), which an AI agent wrote with SynthDive, and one explosion by [Kenney](https://kenney.nl). The answers of the ships are synthetic speech, made with the voice model "libritts_r" of [Piper](https://github.com/rhasspy/piper), which was trained with [LibriTTS-R](http://www.openslr.org/141/) ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). `tools/generate_ship_voices.py` holds their lines and speaks them again after a change. `data/Sounds/LICENSE.txt` lists every file.

`src/audio/SoundLibrary.cpp` lists the files and how loud each one plays, `src/audio/MusicDirector.cpp` which music belongs to which mood, and `src/audio/MatchMood.hpp` how long a fight has to last. `stb_vorbis.c` by Sean Barrett (public domain or MIT) decodes them.

## Planet surface graphics

`python3 tools/generate_planet_surface_atlas.py` (requires Pillow) makes the surface of each biome from the textures in `data/Images/Surfaces/Terrain`. They come from ambientCG, the water of Thea from OpenGameArt. All are public domain (CC0), see `LICENSE.txt` there.

The planet images in `data/Planets` are Terrestrial 02, Arid 02, Magma 02 and Glacial 04 of the [2D Planet Pack 2](https://opengameart.org/content/2d-planet-pack-2) by Screaming Brain Studios (CC0), converted with `tools/convert_planet_png.py`.

## Building and ship graphics

The game loads the sprites in `data/Sprites`. `python3 tools/generate_sprites.py` (requires Pillow) makes them. The artwork of the ships is in `data/Ships`; the pack with the buildings is not part of the repository, and the script says where to put it. To give a building or ship another picture, change its source there and run the script again.

- The special sites in `data/Sprites/Sites` are drawn by `python3 tools/generate_site_sprites.py` (requires Pillow).
- Buildings come from the Pixel Worlds pack. Its licence is in `data/Sprites/LICENSE.txt`: use in games is allowed, passing on the image files on their own is not.
- All ships except the scout are made from [prerendered spaceships](https://retromessiah.itch.io/prerendered-spaceships) by RetroMessiah, licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and changed here: shrunk, brightened and recoloured. Whoever passes on the game must keep this credit; see `data/Ships/Prerendered/LICENSE.txt`.
- Thea and Vulcanic share one set of ships, Desert and Ice the other, each in the colours of the species.
- The scout is the original Galaxy Master sprite, recoloured for every species.
- Every species has its own look in a folder named after its home biome: Thea white and orange, Vulcanic the same buildings in dark grey and red with gold and red ships, Desert alien in teal and orange, Ice alien in blue and cyan. All factions of a match have different species, so they always look different.
- `data/Sprites/Prepared` holds proposed graphics that the game does not use yet.

## Design notes

The world model does not depend on SDL. World positions use floating-point coordinates and are independent of screen pixels. Planet discovery is stored per faction. Rendering only displays planets discovered by the local player.

The current movement is intentionally direct steering rather than full pathfinding. The next navigation milestone can replace it with A* without changing the galaxy data model or renderer.
