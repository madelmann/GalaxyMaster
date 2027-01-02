# Galaxy Master – Claude Handover

@AGENTS.md

`AGENTS.md` holds the working rules and code style. This file carries the current state between sessions, because the VS Code plugin and the Claude app do not share a conversation history. In a session where the line above is not loaded automatically, read `AGENTS.md` yourself.

## Handover routine

**At the start of a session**
1. Work on `feature/master` or a feature branch, not directly on `main`. Changes reach `main`, the version visitors see on GitHub, through pull requests. Bring the branch up to date with `main` first.
2. Read "Current state", "Next steps" and "Session log" below. Compare them with `git log`; if they disagree, the repository is right.
3. Read `GAME_DESIGN.md` and `ARCHITECTURE.md` before substantial work.

**At the end of a session, or when the user asks for a handover**
1. Update the three sections below. Replace what is outdated instead of adding to it.
2. Put lasting decisions where they belong: gameplay in `GAME_DESIGN.md`, technical ones in `ARCHITECTURE.md`. Do not repeat them here.
3. Record what was tried and rejected, and why. The commits do not show this.
4. Offer to commit and push. The other side only sees what has been pushed.

This repository is public: no passwords, keys or private information in this file.

## Project in brief

Space-based real-time strategy game inspired by Anno 1602, rewritten from Delphi in C++20 with SDL3 and CMake.

| File | Content |
|---|---|
| `README.md` | Features, known gaps, build, controls |
| `GAME_DESIGN.md` | Game rules, marked Decided, Proposed or Open |
| `ARCHITECTURE.md` | Technical boundaries and decisions |
| `AGENTS.md` | Working rules and code style |

Build and run:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 1
./build/galaxy-master
```

## Quality standard

Decided by the user on 2026-12-29. Where `AGENTS.md`, `README.md`, `GAME_DESIGN.md` or `ARCHITECTURE.md` say "prototype", read it as "first milestone" of the real game.

- There is no throwaway prototype. All code is written to stay and is the base of the finished game.
- Code is always clean and extensible, with a sound software architecture. Do not take shortcuts with the reason that it is only a prototype.
- A milestone limits the scope of features, never the quality of the code.
- Extensible means clear responsibilities and boundaries. It does not mean building frameworks for features nobody has decided on (see `AGENTS.md`, working rule 4).
- If a temporary solution cannot be avoided, tell the user and record it under "Next steps".

## Current state

As of 2026-12-31, compared with the code. The game and the tests were built and all 15 test areas passed. The start of a match was looked at on all four biomes; it was not played for this summary.

**Working**
- Start screen with galaxy size, home biome, opponents, their behaviour and difficulty, starting credits and seed
- View that opens step by step, exploration with fog, minimap, groups of ships
- Planet surfaces with nine forms shared by all biomes, mountains and three terrain types per biome; command centres in different places
- Special sites with 50% more output for matching buildings
- A small advantage and disadvantage in output for every species
- Buildings, energy, industry, research with nine technologies, repairs, ruins
- Six types of ships from the small and the large Starport, with counters among the four warships
- Combat with selectable targets, conquest with a colony ship, victory by conquest
- Diplomacy with first contact, attitudes, declared wars and peace offers
- Trade in industry and research with prices set by the seller
- Up to three computer opponents with profiles, and two, three or five neutral planets
- Messages, saving and loading, tests for the rules

**Missing from the concept**
- The central planet with its civilization, its awakening and its alien biome
- Faction traits beyond looks, biome tolerance and output, such as weapons, speed or diplomacy
- Defensive ground troops (Barracks are defined but not offered)
- Research victory and diplomatic path
- Colonization, Adaptation and the final project in the technology tree
- Space bar for the newest message, messages about finished buildings and research, sounds for messages and the interface, answers when a ship is selected
- Multiplayer

Where decisions and code contradict each other, see "Conflicts" below.

## Game concept

This section only holds what is not in `GAME_DESIGN.md` in full yet. Economy, trade, diplomacy, neutral factions, computer opponents, warships and conquest have been transferred there; `GAME_DESIGN.md` applies for them. New ideas from design talks are collected here first, and deleted here once transferred. Status labels as in `AGENTS.md`.

### Decided
- **Order of work:** a small, playable single-player game is the first milestone. Multiplayer with friends, the heart of the game, is built on the same code.
- **Not an Anno clone:** managing several colonies must not turn into constant micromanagement.
- **Players:** at most four per match, including expanding computer opponents. Neutral factions do not count.
- **Galaxy size:** a galaxy that is too small for its players is allowed on purpose.
- **Centre of the galaxy (2026-12-30):** reserved for the central civilization. No player, computer opponent or neutral faction starts there.
- **Central planet:** the common goal of the match. Its civilization is strong and out of reach at first.
- **Awakening of the central civilization:** it has three phases, so that a match cannot drag on forever.
  1. Passive, for about the first 30 minutes: it does nothing and hardly builds up its world.
  2. Active: it builds scouts and sends them into space.
  3. Aggressive, towards the end of the match: it expands by force.

  Models: the Guardian of Orion and the Antarans in Master of Orion, the fallen empires in Stellaris.
- **Diplomatic path:** diplomacy alone does not win. The central planet must be taken with the player's own ships, and its civilization always defends itself with full force.
- **Conquering a planet (2026-12-30):** stays as implemented. Warships destroy the command centre and all defences, then a colony ship founds a new command centre.
- **Home planet (2026-12-30):** keeps its implemented size and is visible from the start.
- **Slow start (2026-12-30):** it has proved to have its good sides and stays. The earlier wish for a Starport after 4 to 6 minutes no longer applies; `GAME_DESIGN.md` plans 5 to 10.
- **Ground troops:** a few types, only for defence. They stay on the planet where they were built and are placed freely there. They cost somewhat less than defence towers. They cannot cross buildings, so paths must be left open and a planet is not simply filled with buildings. Ships can attack them like buildings.
- **Notifications:** three levels: urgent, important and info. A click on the message, or the space bar for the newest one, jumps to the place of the event. The camera never jumps by itself. Similar messages are grouped ("3 buildings finished"). Info disappears after a few seconds; urgent messages stay until the player clicks them, except those about fighting (2026-12-30): they disappear by themselves, because enemies attack so often. Enemy ships are only reported if they are armed.

| Ground troop | Strong against | Weak against |
|---|---|---|
| Rocket squad | Battleships | Fighters |
| Anti-aircraft tank | Fighters | Bombers |
| Mobile laser gun | Bombers | Battleships |

These three ground troops are decided. Costs, strengths and names can still change.

### Proposed
- **Planet size and ground troops (2026-12-31, recommendation recorded on the user's request):** keep the number of planets. First give the ground a meaning with terrain and special sites, then make the small planets larger (smallest radius 24 instead of 13, `GalaxyGenerationConfig::mMinimumRadius`). Ground troops wait until the user has played that. They are only worth building if being able to move is better than one more tower; see "Simulation of planet size and number".
- Ground troops defend their area by themselves; the player only steps in when wanted.
- All victory types run through the central planet, for example with a research wonder built there.
- Start of the phases: active from about 30 minutes, aggressive from about 80 minutes, as settings. All players get an urgent message at each change. The aggressive phase sends fleets to the strongest player first; while they are away, its planet is less well protected.
- Notification details: urgent with a sound and a striking color, important with a quiet sound, info without sound. A second key returns to the previous view. A list keeps all messages.
- Besides a fixed amount, a seller can choose to sell only the industry that would otherwise be lost.
- Colonies are set up by hand and then run themselves by simple rules.
- Events such as discoveries, epidemics or pirate raids create stories without a complex economy.

### Simulation of planet size and number
600 matches between computer players on 2026-12-31: normal difficulty, mixed profiles, small and medium galaxy, 30 seeds each. Share decided within 120 minutes:

| Variant | 2 factions | 4 factions |
|---|---|---|
| Current rules (17 or 33 planets, radius 13 to 34) | 43% | 3% |
| Fewer planets (10 or 18) | 25% | 0% |
| Larger planets (radius 24 to 34) | 42% | 7% |
| Fewer and larger planets | 22% | 0% |

- A smaller galaxy with fewer and larger planets gave the same result as the last row.
- After 60 minutes, buildings cover about 13% of the land, 9% with larger planets. Computer players follow fixed plans; people would build more.
- Towers reach about 26% of the land, 19% with larger planets. There are gaps already, but also room for more towers.
- People play differently, so this only shows a tendency. The simulation is not part of the repository.

### Postponed: the central civilization
Noted on the user's request, but to be thought over again later. Do not build any of this before that talk. Keeping the centre free is not affected.
- Gifts of credits improve its attitude towards a player. When it turns aggressive, it attacks that player last and perhaps gives technology.
- A strong shield and fixed towers protect it from early attacks from the start.
- Whoever takes its home planet wins at once, even if it has conquered other planets.
- If it conquers the whole galaxy, all players lose.
- Still unclear: whether a late technology that switches off its shield is the path for research. The user was not convinced by the first version of the three paths (fleet, gifts, shield technology).
- Still unclear: whether rivals can see and counter a player's influence on it.

### Open
- How the homeworlds are spread around the centre, so that nobody has a clear advantage.
- What is at the centre until the civilization is built: an empty place or an unreachable planet.
- Whether the slow start still needs more decisions, so that it does not become waiting. Special sites are meant to help here.
- How ground troops cope with buildings in water, lava or mountains.
- Whether the player should choose the site of a new command centre. So far the game does.
- How destroyers fare against the three ground troops.
- Whether energy can be traded too. So far only industry and research can.
- Whether a trade route can be disrupted, for example by a blockade of one of the planets.

## Conflicts

Decisions that the code contradicts, found on 2026-12-31. Delete an entry once it is solved. The contradictions between the documents found that day are corrected.

1. **Centre of the galaxy.** Decided: reserved for the central civilization. Code: the player's homeworld is always at (0, 0) (`Galaxy::generate`, `createMatchSetup`). Opponents get the planets farthest from the other homeworlds, neutral planets what is left. Nothing keeps the centre free.
2. **Length of a match.** Decided: 60 to 120 minutes. Nothing in the code brings a match to an end; the awakening of the central civilization is meant to do that and is missing. In simulated matches between computer players, 43% with two factions and 3% with four were decided within 120 minutes; see "Simulation of planet size and number".

### Developed differently, accepted
Not conflicts, only so that nobody "repairs" them:
- Colony ships come with Spaceflight, before any weapons in space. The first idea was to research weapons first. Section 11 of `GAME_DESIGN.md` still plans a technology of its own for them.
- Conquest needs a colony ship, and the slow start stays (both decided on 2026-12-30). In the simulation the first Starport stood after about 8 to 10 minutes, depending on the biome, and the first colony after 10 to 12.
- Added without being in the first concept: opening the view step by step, prices set by the seller, research exchange with resale, difficulty, repairs, ruins, stored ship groups.

## Next steps

1. Correct the start position (conflict 1): the player's homeworld moves away from the centre, and no homeworld or neutral planet is placed there. The first view, the limited view around the homeworld and the tests depend on the position.
2. Make the small planets larger, then play it and decide about ground troops.
3. Talk about the postponed points on the central civilization, then build it. The length of a match depends on it.
4. Add the missing notifications.
5. Computer players put a building on the next free site, even a Drilling Tower that a Refinery could use better later.
6. Transfer the rest of the game concept to `GAME_DESIGN.md` and `ARCHITECTURE.md` (done by the user).

## Session log

Newest first; keep about the last five entries.

### 2027-01-02, answers of the ships
- Branch `feature/ship-voices`, built on `feature/sound`. Decided by the user: ships answer when they get an order, with several lines for each ship that take turns; of a group several answer, but never more than 5.
- Chosen without asking: English lines like the rest of the interface, another order cuts off the answers to the one before, the same order is not answered twice at once, and there is a volume of its own in the options.
- The user found two versions too slow: answers one after the other (4 seconds for five), and answers spread over 2 seconds. He pointed to StarCraft, where one unit speaks for the selection. Now the most valuable ship leads at once, and up to two others join in quietly 0.12 seconds apart. The lines were shortened to about 0.8 seconds. With `kMaxAnswers` 1 only the leading ship speaks; the user has not decided yet.
- The speech is synthetic (Piper with `libritts_r`). Ready-made packs of human voices have few lines and none for each type of ship, and the sites with them could not be reached. Speech recognition understood all 146 files.

### 2027-01-02, sounds
- Branch `feature/sound`, asked for by the user: background music that reacts to the situation, and sounds for weapons and explosions, all from free files. The user merged `main` into it on 2027-01-02.
- The user found the first version far too restless and its music unfitting: pieces of about 75 seconds, and five moods that each began a new piece. Discarded: music from `game-audio-by-genre` (Council of Maps and Stone by Stone sound like a historical strategy game), and moods of their own for tension and for the defence of planets.
- Now there are only calm and battle, besides the menu and silence under the melody for victory or defeat. A battle counts after 4 seconds and its music lasts at least 60 (both set by the user), calm at least 120. Calm pieces last 3 to 7 minutes, end by themselves, and go on where they were after a battle. Menus do not change the music of a running match.
- In six simulated matches of 90 minutes the music changed 23 instead of 84 times an hour.
- The music is from the space game Pioneer, CC BY-SA 3.0; the effects are CC0. It was chosen by the category Pioneer gives each piece and by measurements. The user finds it much better and more fitting than the first version.
- kenney.nl and opengameart.org could not be reached from the Claude app, so their packs were not compared.
- Open: sounds for messages and the interface. Their sliders are still placeholders.

### 2027-01-01, isometric planets
- Branch `feature/isometric-view`, decided by the user: only the surface of a planet is isometric, because the buildings are drawn that way. Galaxy, camera, minimap and fog stay as they are.
- The tile grid stays square. `gridToGalaxy` and `galaxyToGrid` in `PlanetMap.cpp` turn and squash it within its planet, so buildings also fight and repair from where they are seen. Decided by the user: ranges of buildings are ellipses on that surface (`surfaceDistance`), also for ships that fire at them, so a tower covers the same share of the ground as before. The balance was not checked.
- The game computes each surface as one picture from ground textures (`src/render/Landscape.cpp`), all planets in the background from the start of a match.
- Decided by the user: the game does not leave computed pictures or other data waste on the player's disk. Do not propose a cache there.
- Discarded: an isometric galaxy. Minimap and fog no longer fitted. Discarded: pictures computed beforehand, which only worked for one seed.
- Clicks on buildings go by the visible pixels of the frontmost picture (`Renderer::buildingTileAt`, `Game::pointedPosition`), because pictures reach beyond their tiles. The rules still only know tiles.
- The front edge of a planet ends in a cliff, which is part of the picture and reaches about 22 units below the surface. It closes the dark gap between the ground and the marked range. The rules do not know it.
- Mountains cover buildings, ruins and special sites behind them (`render/MountainSheet`). Clicks still go through them, so that hidden buildings can be reached; the white frame and the bars are never covered. Own construction sites and the placement preview are now sorted from back to front with the buildings instead of lying over all of them.
- Water and lava move: `render/LiquidMotion` computes seamless series of light at the start of the program, drawn over the open liquid only. Speed and strength are set there. The user found the first water too fast and the first lava almost still, so the water got slower, and dark crust and glow now drift over the lava. Quicksand stands still. Discarded: a net of bright lines on the water, which looked like a swimming pool.
- Merged with replacing buildings and 16 ship directions from `main`. To replace a building the player points at its picture, as for every other click (`Game::placementPosition`); the new one is drawn in front of the old one.
- Open: shadows of buildings end at a mountain in front of them instead of climbing it, and the tile atlases with their script and tests are only left over from the old surfaces.

### 2027-01-01
- Options screen with tabs, chosen by the user from two drafts. Placeholders are locked and marked SOON, so are Multiplayer on the start screen and its tab. Debug mode can only be switched on in `config.ini`; its tab is hidden otherwise. `feature/new-interface` has only the screen; `feature/options` makes the settings work that were quick to build.
- Everything the player sets is kept for the next start, also the choices on the start screen except the seed: `Game::saveChangedSettings` notices every change by itself. The background of all menus belongs to the start screen and must not move.
- On Linux `Platform` prefers X11: under Wayland without `libdecor` the window had no frame and could not be moved.
- Still placeholders in the options: volume of the interface and the messages, sound device, resolution, monitor, frame limit, brightness, colour-blind mode, tooltips, language, revealing the map, showing the plans of opponents.
- New look of the interface on the branch `feature/new-interface`: own font and icons, panels and buttons drawn by the code instead of the old bitmaps. The layout stays almost the same. The bitmaps in `data/Images/Interface` that are no longer used were kept.
- Discarded: ready-made interface packs. Kenney's looked too bright and flat beside the other artwork, the lines of Wenrexa's are too fine for small panels.
- New surfaces for all four biomes on the branch `feature/new-graphics`, made from CC0 textures of ambientCG. The mountains keep the ridges drawn by the script; a rock texture alone looked flat.
- Discarded: Rock062 for the mountains. Its upper and lower border do not match well enough, which the terrain test found.
- New planet images for all four biomes and new water for Thea on the same branch. The old `desert.bmp` carried a Vecteezy watermark and must not come back.
- Discarded: the original colours of the water texture. They were too bright and made the repetition obvious.
- The screenshots in `docs/screenshots/` show the old look.
- New ships on the branch `feature/new-ships`, as a draft the user has not confirmed yet. They replace Firebird and Interstellar, whose licences were unclear, and the ships joined from several hulls. Fighter and destroyer of Desert and Ice look alike, because the pack has only three ships in that style.

### 2026-12-31
- The planet surfaces and special sites were merged into `main` through pull requests. It now holds the C++ game.
- Updated `README.md` for visitors, with screenshots in `docs/screenshots/`. They are real frames with the computer also playing the human side, rendered offscreen by a temporary program that is not in the repository. Retake them when the look of the game changes much.
- Compared the concept with the code itself, built and ran the tests, and simulated 16 matches between computer players. Result in "Conflicts"; no code changed.
- Corrected outdated passages in `GAME_DESIGN.md`, `ARCHITECTURE.md`, `AGENTS.md` and `README.md`: zoom behaviour, scope of the first milestone, multiplayer, galaxy setup, implemented technologies. Moved the faction traits to section 5 of `GAME_DESIGN.md`.
- Talked about ground troops: the user sees no reason for them on small planets and feared that larger planets make a match too long. The simulation does not confirm this fear.
- Discarded: fewer but larger planets. In the simulation more matches ended in a stalemate.
- Planned the surfaces instead of leaving them to chance: before, Thea had 0 to 76% water and Desert was empty. Built forms with mountains and an atlas for each biome.
- Decided by the user: all biomes share the same forms and differ in what fills them and in their special sites. Discarded: forms of their own for each biome; with only two each they repeated too often.
- Discarded: a fixed site for the command centre in the middle of the planet. All settled planets would look alike.
- In 120 simulated matches with two factions each, 26% were decided within 120 minutes, 39% with the old surfaces. An earlier version of the forms had 29%, so the effect is probably real. Where the command centre stands hardly mattered. The reason is not known.
- Built the special sites on the branch `feature/special-sites`: 3×3 tiles, +50%. The user set the ranges: 0 to 3 on medium planets, 2 to 5 on large ones and homeworlds; small ones have 0 to 2. Homeworlds roll independently of each other. Discarded: a fixed number for each size, and equally many sites on all homeworlds of a match. Discarded: sites of 2×2 tiles, because larger buildings would not fit in mountains and liquids.
- With the sites, 38% of 120 simulated matches with two factions were decided within 120 minutes, close to the 39% with the old surfaces. Without them it was 26%.
- Decided by the user: quicksand on Desert; its head start in research may stay, but every species gets a small advantage and disadvantage. The assumed disadvantage of Desert in industry does not exist, so values for a balance were simulated.
- The user accepted these values; built on the branch `feature/species-traits` (`economy::speciesTraits`). They are derived from the home biome and not saved, so they also count in older saved games. Of 80 matches each, the gap between the species with most and fewest planets shrank from 3.5 to 1.5 with settlers (30 minutes) and from 2.7 to 1.6 with conquerors (60 minutes). Slightly stronger values were tried with conquerors and discarded: Vulcanic then led and Desert was last.
- `PlanetSurfaceTerrainMapping.tsv` is an older plan for the artwork that nothing uses any more.

### 2026-12-30
- Compared the concept with `GAME_DESIGN.md`, `ARCHITECTURE.md` and the code. Corrected sections 3 and 8 of `GAME_DESIGN.md`, added the alien biome to sections 4 and 5, and removed from this file what had been transferred.
- Decided: conquest and size of the home planet stay as implemented, the slow start stays, the centre is reserved for the new civilization.
- Discarded: taking over a command centre by keeping a ship above it. The implemented way with a colony ship is kept.

### 2026-12-29
- Agreed to use this file as the handover between the VS Code plugin and the Claude app.
- Discussed the goal of the game by voice; result in "Game concept".
- Clarified: "prototype" only means the first milestone, see "Quality standard".
- Settled factions, biomes, neutral factions and computer opponents in outline; first contact and attitudes too.
- Discarded: a diplomacy pop-up that interrupts the match, and surprise attacks without warning once relations are settled.
- Discarded: a purely diplomatic victory. Investing only in diplomacy would be too easy.
- Discarded: shared victory for an alliance. Everyone could simply team up, and an alliance with only one winner would force intrigue.
- Discarded: separate raw materials (ore, water, crystals) and food, to avoid managing goods. Factions trade industry and research points for credits instead.
- Discarded: moving industry between own planets. A player could hide in a corner with one industrial world that supports the whole empire, and building up each planet would lose its point.
- Discarded: parts of the central fleet staying neutral after gifts. A civilization under attack defends itself.
- Discarded: a bonus for similar buildings next to each other. Special sites give the bonus instead.
- Discarded: exploring a partly hidden home planet with a first unit. The planet is small, and building troops for it would take too long.
- Discarded: attacking ground troops and troop transports, as too complex.
- Discarded: real trade ships.
- Discarded: direct swaps such as research for industry, to keep interface and balancing simple.
- Discarded: trade that turns industry into credits without a buyer, because the partner would have no reason to agree.
- Discarded: a full Anno-style economy, as too large for this project.

### 2026-12-28 (from the commits, last one 00:43 on 2026-12-29)
- Added buildings, interface, build orders, simple AI and match setup; refactored the architecture.
- Added the context-sensitive mouse cursor, fixed a scrolling issue and reworked the transition tiles.
- Decisions and discarded ideas from the VS Code session: not recorded here yet.
