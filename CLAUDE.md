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

As of commit `8396d41` (2026-12-29), taken from the documentation and commit history. Not checked by building or playing.

**Outdated:** The user reports that newer work is not pushed yet: building ships, attacking other ships and planets, and taking over planets. Update this section from the real code once that work is on `feature/master`.

**Working**
- Start screen, generated galaxy, continuous zoom from galaxy to planet surface
- Building placement, build queue and demolition; credits, industry, research and energy
- First three technologies: Mining, Rocketry, Spaceflight
- Up to three AI opponents that develop their homeworld in a fixed build order
- Colonization for 250 credits, instant and without a ship

**Missing**
- Building and selecting ships. Movement and drawing code and the `MoveShips` command exist, but nothing creates a ship.
- AI expansion, exploration and combat
- Planetary units, combat, save games, multiplayer
- Discovery by sensors: all planets are currently revealed

## Game concept (discussed 2026-12-29)

Newer than `GAME_DESIGN.md`; where they differ, this section applies. Move it into `GAME_DESIGN.md` once the unpushed work is merged, then delete it here. Status labels as in `AGENTS.md`.

### Decided
- **Order of work:** a small, playable single-player game is the first milestone. Multiplayer with friends, the heart of the game, is built on the same code.
- **Not an Anno clone:** a full Anno-style economy is too large for this project. Managing several colonies must not turn into constant micromanagement.
- **Problem to solve:** the current gameplay is mostly waiting. The ground phase should keep asking for decisions that matter later, for example mine first (into space sooner) or research first (weapons sooner).
- **Players:** at most four per match.
- **Match length:** 120 minutes at most, except when evenly matched players keep pushing each other back.
- **Galaxy size:** chosen at match start. A galaxy that is too small for its players is allowed on purpose.
- **Central planet:** a planet in or near the middle of the galaxy is the common goal. A strong civilization lives there and is out of reach at first.
- **Central planet over time:** it must become beatable, so that a match cannot drag on forever.
- **No formal alliances:** players cooperate through trade agreements and by exchanging resources or research. In the end one player wins alone.
- **Several ways to win:** conquest is not the only one; research and diplomacy are the others. An economic victory is left out for now.
- **Resource sites:** production depends on special places on a planet, such as a mountain for an ore mine or water for energy. This makes planets differ and worth competing for.
- **Factions:** they differ in traits as well as graphics, linked to their home biome. Example: the ice faction gets more energy from water.
- **Opening:** a civilization develops on its home planet and reaches space fairly quickly. A scout ship explores the galaxy first. Aggression in space is impossible until space weapons are researched.

### Proposed
- All victory types run through the central planet: conquer it, win it over by diplomacy, or build a research wonder there.
- 10 to 15 planets per player as the default galaxy size.
- The central civilization weakens over time, or a technology makes it vulnerable.
- Colonies are set up by hand and then run themselves through trade routes and simple rules.
- Events such as discoveries, epidemics or pirate raids create stories without a complex economy.

### Open
- Whether the current model with energy, research and industry points, close to Master of Orion, is right for this game at all.
- Which activities the player has on the ground, and which resources and sites exist.
- The traits of each faction.
- How a diplomatic victory works when there are no alliances and only one winner.
- Whether eliminating all opponents, or conquering the whole galaxy as in `GAME_DESIGN.md`, still counts as a victory.
- Whether colony ships also need space weapons first, or only spaceflight.

### Differences from `GAME_DESIGN.md`
- Section 3: planets differ only by richness and base energy there; resource sites are new.
- Section 5: faction traits beyond biome tolerance are deferred there; they are now wanted.
- Section 8: the central planet and its civilization are missing there.

## Next steps

1. Push the unpushed work on ships and combat, then correct "Current state".
2. Move the game concept into `GAME_DESIGN.md`.
3. Settle with the user what the player does on the ground in the first ten minutes, and whether the economy model stays. Do not rebuild the economy before that.

## Session log

Newest first; keep about the last five entries.

### 2026-12-29
- Agreed to use this file as the handover between the VS Code plugin and the Claude app.
- Discussed the goal of the game by voice; result in "Game concept".
- Clarified: "prototype" only means the first milestone, see "Quality standard".
- Discarded: shared victory for an alliance. Everyone could simply team up, and an alliance with only one winner would force intrigue.
- Discarded: a full Anno-style economy, as too large for this project.

### 2026-12-28 (from the commits, last one 00:43 on 2026-12-29)
- Added buildings, interface, build orders, simple AI and match setup; refactored the architecture.
- Added the context-sensitive mouse cursor, fixed a scrolling issue and reworked the transition tiles.
- Decisions and discarded ideas from the VS Code session: not recorded here yet.
