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

## Current state

As of commit `8396d41` (2026-12-29), taken from the documentation and commit history. Not checked by building or playing.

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

## Next steps

Not decided yet. To be filled in with the user.

## Session log

Newest first; keep about the last five entries.

### 2026-12-29
- Agreed to use this file as the handover between the VS Code plugin and the Claude app.

### 2026-12-28 (from the commits, last one 00:43 on 2026-12-29)
- Added buildings, interface, build orders, simple AI and match setup; refactored the architecture.
- Added the context-sensitive mouse cursor, fixed a scrolling issue and reworked the transition tiles.
- Decisions and discarded ideas from the VS Code session: not recorded here yet.
