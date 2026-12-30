# Galaxy Master – Claude Handover

@AGENTS.md

`AGENTS.md` holds the working rules and code style. This file carries the current state between sessions, because the VS Code plugin and the Claude app do not share a conversation history. In a session where the line above is not loaded automatically, read `AGENTS.md` yourself.

## Handover routine

**At the start of a session**
1. Work on the branch `feature/master`. `main` only holds the old Delphi version from 2009.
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

As of commit `44a1007` (2026-12-30), taken from the documentation and partly checked in the code. Not built or played for this summary.

**Working**
- Start screen with galaxy size, home biome, opponents, their behaviour and difficulty, starting credits and seed
- View that opens step by step, exploration with fog, minimap, groups of ships
- Buildings, energy, industry, research with nine technologies, repairs, ruins
- Six types of ships from the small and the large Starport, with counters among the four warships
- Combat with selectable targets, conquest with a colony ship, victory by conquest
- Diplomacy with first contact, attitudes, declared wars and peace offers
- Trade in industry and research with prices set by the seller
- Up to three computer opponents with profiles, and two, three or five neutral planets
- Messages, saving and loading, tests for the rules

**Missing from the concept**
- The central planet with its civilization, its awakening and its alien biome
- Special sites with a bonus for matching buildings
- Faction traits beyond looks and biome tolerance
- Defensive ground troops (Barracks are defined but not offered)
- Research victory and diplomatic path
- Space bar for the newest message, messages about finished buildings and research
- Multiplayer

**Known conflict:** The player's homeworld is always at the exact centre of the galaxy (`Galaxy.cpp`, position 0, 0; `MatchSetup.cpp`). The centre is reserved for the new civilization, see "Next steps".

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
- **Biomes:** the four existing ones stay. A fifth, alien one is added only for the central civilization.
- **Special sites:** a building gets a bonus when it stands on a matching site, for example a mine on a mountain more industry, a power plant in water more energy. It can also be built elsewhere, but yields less there. This keeps decisions on the ground and makes planets differ and worth competing for.
- **Faction traits:** factions also differ in strengths, not only in looks and biome tolerance; see the table below.
- **Conquering a planet (2026-12-30):** stays as implemented. Warships destroy the command centre and all defences, then a colony ship founds a new command centre.
- **Home planet (2026-12-30):** keeps its implemented size and is visible from the start.
- **Slow start (2026-12-30):** it has proved to have its good sides and stays. The earlier wish for a Starport after 4 to 6 minutes no longer applies; `GAME_DESIGN.md` plans 5 to 10.
- **Ground troops:** a few types, only for defence. They stay on the planet where they were built and are placed freely there. They cost somewhat less than defence towers. They cannot cross buildings, so paths must be left open and a planet is not simply filled with buildings. Ships can attack them like buildings.
- **Notifications:** three levels: urgent, important and info. A click on the message, or the space bar for the newest one, jumps to the place of the event. The camera never jumps by itself. Similar messages are grouped ("3 buildings finished"). Info disappears after a few seconds; urgent messages stay until the player clicks them, except those about fighting (2026-12-30): they disappear by themselves, because enemies attack so often. Enemy ships are only reported if they are armed.

| Faction | Strengths (first draft) | Typical sites on its biome |
|---|---|---|
| Thea (Earth-like) | All-rounder; trade and diplomacy | Some mountains and some water |
| Desert (Dune-like) | Frugal; fast, so good scouts and early expansion | Rocks for industry, crystal fields for research |
| Vulcanic | Industry and weapons | Many mountains for industry, lava for energy |
| Ice | Research and energy | Much frozen water for energy, few mountains |

The user agreed to this direction. Numbers and exact effects are not set.

| Ground troop | Strong against | Weak against |
|---|---|---|
| Rocket squad | Battleships | Fighters |
| Anti-aircraft tank | Fighters | Bombers |
| Mobile laser gun | Bombers | Battleships |

These three ground troops are decided. Costs, strengths and names can still change.

### Proposed
- Ground troops defend their area by themselves; the player only steps in when wanted.
- All victory types run through the central planet, for example with a research wonder built there.
- Start of the phases: active from about 30 minutes, aggressive from about 80 minutes, as settings. All players get an urgent message at each change. The aggressive phase sends fleets to the strongest player first; while they are away, its planet is less well protected.
- The alien biome of the central planet is an ocean or crystal world.
- Notification details: urgent with a sound and a striking color, important with a quiet sound, info without sound. A second key returns to the previous view. A list keeps all messages.
- "Frugal" for the desert faction means that its buildings use less energy (it was first described as using little water).
- Besides a fixed amount, a seller can choose to sell only the industry that would otherwise be lost.
- Colonies are set up by hand and then run themselves by simple rules.
- Events such as discoveries, epidemics or pirate raids create stories without a complex economy.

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
- How large the bonus of a site is. Mountains do not exist in the terrain yet, and water is blocked for buildings. How ground troops cope with buildings in water or lava is open.
- How destroyers fare against the three ground troops.
- Numbers and effects of the faction traits.
- Whether energy can be traded too. So far only industry and research can.
- Whether a trade route can be disrupted, for example by a blockade of one of the planets.

### Differences from `GAME_DESIGN.md`
- Section 4: only four biomes there; the alien biome is missing.
- Section 5: faction traits beyond biome tolerance are deferred there; they are now wanted.

## Next steps

1. Correct the start position: the player's homeworld moves away from the centre, and no homeworld or neutral planet is placed there. The first view, the limited view around the homeworld and the tests depend on the position.
2. Special sites on planets, with terrain for them.
3. Talk about the postponed points on the central civilization, then build it.
4. Faction traits, ground troops and the missing notifications.
5. Transfer the rest of the game concept to `GAME_DESIGN.md` and `ARCHITECTURE.md` (done by the user).

## Session log

Newest first; keep about the last five entries.

### 2026-12-30
- Compared the concept with `GAME_DESIGN.md`, `ARCHITECTURE.md` and the code. Corrected sections 3 and 8 of `GAME_DESIGN.md` and removed from this file what had been transferred.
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
