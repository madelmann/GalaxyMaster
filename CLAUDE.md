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

**Outdated:** The user reports that newer work is not pushed yet: building ships, attacking other ships and planets, and taking over planets. As the user remembers it, a click anywhere on a planet starts the attack, ships then attack the command centre automatically, and defence towers cannot be attacked. Update this section from the real code once that work is on `feature/master`.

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

Newer than `GAME_DESIGN.md`; where they differ, this section applies. New ideas from design talks are collected here first. The user transfers them to `GAME_DESIGN.md` and `ARCHITECTURE.md` later; delete here what has been transferred. Status labels as in `AGENTS.md`.

### Decided
- **Order of work:** a small, playable single-player game is the first milestone. Multiplayer with friends, the heart of the game, is built on the same code.
- **Not an Anno clone:** a full Anno-style economy is too large for this project. Managing several colonies must not turn into constant micromanagement.
- **Problem to solve:** the current gameplay is mostly waiting. The ground phase should keep asking for decisions that matter later, for example mine first (into space sooner) or research first (weapons sooner).
- **Players:** at most four per match, including expanding computer opponents. Neutral factions do not count.
- **Match length:** 120 minutes at most, except when evenly matched players keep pushing each other back.
- **Galaxy size:** chosen at match start. A galaxy that is too small for its players is allowed on purpose.
- **Central planet:** a planet in or near the middle of the galaxy is the common goal. A strong civilization lives there and is out of reach at first.
- **Awakening of the central civilization:** it has three phases, so that a match cannot drag on forever.
  1. Passive, for about the first 30 minutes: it does nothing and hardly builds up its world.
  2. Active: it builds scouts and sends them into space.
  3. Aggressive, towards the end of the match: it expands by force.

  Models: the Guardian of Orion and the Antarans in Master of Orion, the fallen empires in Stellaris.
- **No formal alliances:** players cooperate through trade routes and research exchange (see "Trade" and "Research exchange"). In the end one player wins alone.
- **Several ways to win:** conquest is not the only one; research and diplomacy are the others. There is no trade victory; trade is a strategy, not a goal of its own.
- **Economy:** it stays with credits, research, industry and energy, as in `GAME_DESIGN.md`. There are no separate raw materials and no food. The main choice is the direction: more research, or more industry and so faster construction of buildings and ships.
- **Special sites:** a building gets a bonus when it stands on a matching site, for example a mine on a mountain more industry, a power plant in water more energy. This keeps decisions on the ground and makes planets differ and worth competing for.
- **Building without a site:** a mine can also be built without a mountain, but yields less. Otherwise a planet without mountains would have no industry at all.
- **Trade:** an automatic trade route is a purchase of industry points between two factions. The seller loses industry and gains credits; the buyer pays these credits and gains the industry. Nothing is created or lost: what one side gives, the other receives.
- **Trade only against credits:** industry and research are never swapped directly. A player who wants industry for research sells the one and buys the other.
- **Trade terms:** a route connects one planet of each side, because industry belongs to a planet. The seller names the price per point, and the buyer accepts or declines. The route pauses while the buyer has no credits. Bought industry has an upper limit, so that a rich player cannot buy unlimited building speed.
- **Trade amount:** the seller sets how much industry to give, the buyer how much to receive. Only the smaller of the two amounts is traded and paid. Example: 10 offered and 6 wanted means 6 are traded, and the other 4 stay with the seller.
- **No resale:** bought industry only counts for construction on the receiving planet and cannot be sold on. This closes the way around the rule on own planets with the help of another player.
- **Research exchange:** it works like trade. The seller gives up research points that are not needed, and the buyer pays credits for them. Both sides set their amounts as for industry, and only the smaller one is traded. It is not tied to planets, because research belongs to the whole empire.
- **Resale of research:** allowed, unlike industry, because bought research ends up in the common pool of the empire. Making a profit from the difference between buying and selling price, without using the research, is a wanted strategy.
- **Showing connections:** a research exchange appears as a line between the two homeworlds, only on the galaxy map and not at the closer zoom levels. An industry route is a line directly between the two trading planets, not between the factions.
- **Trade ships are only a picture:** a stylized ship moves back and forth along the line. It is not a real unit, neither now nor in the finished game, and cannot be attacked. The exchange itself is continuous and does not depend on the ship arriving.
- **Industry inside an empire:** it stays on its planet and cannot be moved between a player's own planets. Only trade with other factions moves industry.
- **Unused output:** industry and energy exist only on the planet that produces them and are lost there when not used. Research is collected for the whole empire.
- **Factions:** one per biome, differing in traits as well as graphics; see the table below.
- **Biomes:** the four existing ones stay. A fifth, alien one is added only for the central civilization.
- **Typical sites:** each biome has its own typical special sites. Foreign biomes can be colonized, but with more effort than the home biome.
- **Diplomatic path:** diplomacy alone does not win. The central planet must be taken with the player's own ships, and its civilization always defends itself with full force. What diplomacy achieves there is postponed, see below.
- **Neutral factions:** they stay on their home planet, found no colonies and are not hostile by default. They can take part in multiplayer matches too. Each starts on a random planet with a random biome, which may be the same as a player's, but never on the central planet or with its alien biome.
- **Computer opponents:** they can also take part in multiplayer matches. A random factor decides whether each one is hostile to a player.
- **First contact:** when a player first meets a faction, a message at the edge of the screen asks for an attitude: friendly, neutral or hostile. The match does not pause. Ships that meet act according to the attitude.
- **Unsettled relations:** as long as two factions have had no contact, or have not yet settled on neutral or better, either may attack the other at once, without announcement. Neutral is therefore not in force automatically.
- **Computer opponents at first contact:** the aggression value rolled for each one decides whether it attacks or stays neutral. The same rule applies to them as to players.
- **Different attitudes:** the worse one of the two applies. If one side is hostile, they are at war. Trade and research exchange need both sides to be friendly.
- **Changing the attitude:** possible at any time. Once relations are settled as neutral or better, a change to hostile is a declaration of war with a warning period. The other side is told at once ("This player has declared war on you"), and until the period ends neither side can attack the other. It applies equally to players and computer opponents. The length is a setting, about 30 seconds by default. It gives time to prepare ships and defences.
- **Ending a war:** one side offers peace and the other must accept. Afterwards both are neutral. A peace offer can include a gift of credits to the other side, or demand them from it.
- **Notifications:** one system tells the player about events, in three levels: urgent, important and info. A click on the message, or the space bar for the newest one, jumps to the place of the event. The camera never jumps by itself. Similar messages are grouped ("3 buildings finished"). Info disappears after a few seconds; urgent messages stay until the player clicks them, except those about fighting (2026-12-30): they disappear by themselves, because enemies attack so often. Enemy ships are only reported if they are armed.
- **Earlier spaceport:** the player must be able to build it sooner than now. Suggested: after 4 to 6 minutes instead of 5 to 10.
- **Small spaceport:** comes early and builds scouts, colony ships and light fighters. Scouts and colony ships need only spaceflight. Fighters also need space weapons, so that the peaceful opening stays.
- **Large spaceport:** a building of its own, not an upgrade of the small one. It comes later and builds bombers, destroyers and battleships. The old Delphi version already had a small and a large ship factory with artwork (branch `main`).
- **Home planet:** rather small and fully visible from the start.
- **Ground troops:** a few types, only for defence. They stay on the planet where they were built and are placed freely there. They cost somewhat less than defence towers. They cannot cross buildings, so paths must be left open and a planet is not simply filled with buildings.
- **Attacks on planets:** only by spaceships. There are no attacking ground troops and no troop transports, because moving troops around would be too complex.
- **Conquering a planet:** the ships first defeat the defence. Then one of them must stay above the command centre for a while until it is taken over. During this time the defender can still send help.
- **Choosing the target:** the player chooses what ships attack on a planet: a single building, a defence tower or a ground troop, not only the planet as a whole.
- **Strengths and weaknesses:** the rock-paper-scissors principle applies between ground troops and types of ships; see the second table below.
- **Opening:** a civilization develops on its home planet and reaches space fairly quickly. A scout ship explores the galaxy first. Aggression in space is impossible until space weapons are researched.

| Faction | Strengths (first draft) | Typical sites on its biome |
|---|---|---|
| Thea (Earth-like) | All-rounder; trade and diplomacy | Some mountains and some water |
| Desert (Dune-like) | Frugal; fast, so good scouts and early expansion | Rocks for industry, crystal fields for research |
| Vulcanic | Industry and weapons | Many mountains for industry, lava for energy |
| Ice | Research and energy | Much frozen water for energy, few mountains |

The user agreed to this direction. Numbers and exact effects are not set.

| Ground troop | Strong against | Weak against |
|---|---|---|
| Rocket squad | Heavy battleships | Fighters |
| Anti-aircraft tank | Fighters | Bombers |
| Mobile laser gun | Bombers | Heavy battleships |

| Warship | Task | Weak point |
|---|---|---|
| Fighter | Fast and cheap; intercepts scouts and bombers | Destroyers |
| Bomber | Attacks towers, ground troops and battleships | Fighters |
| Destroyer | Escort; protects the fleet from fighters | Ground targets, battleships |
| Battleship | Slow and expensive; strong against towers and destroyers | Bombers |

In space this closes the circle: fighters beat bombers, bombers beat battleships, battleships beat destroyers, and destroyers beat fighters. A good fleet has to be mixed.

These three ground troops and four types of warships are decided. Costs, strengths and names can still change.

### Proposed
- About three types of ground troops. They defend their area by themselves; the player only steps in when wanted.
- Against waiting on the home planet: space is so tight that not everything fits; early buildings are replaced later. The user said yes in general, but not to each point.
- After a click on a planet without a specific target, ships attack the defence first and the command centre last.
- All victory types run through the central planet, for example with a research wonder built there.
- Start of the phases: active from about 30 minutes, aggressive from about 80 minutes, as settings. All players get an urgent message at each change. The aggressive phase sends fleets to the strongest player first; while they are away, its planet is less well protected.
- The alien biome of the central planet is an ocean or crystal world.
- Neutral factions are peaceful partners for trade and research exchange whom players can court.
- Notification details: urgent (attack, declaration of war) with a sound and a striking color; important (first contact, finished research, trade offer, paused trade route) with a quiet sound; info (finished building) without sound. A second key returns to the previous view. An attack is reported once per place. Open decisions stay until the player reacts. A list keeps all messages.
- What a peace offer gives or demands changes hands only when the other side accepts. Computer opponents weigh the offer against their aggression value.
- "Frugal" for the desert faction means that its buildings use less energy (it was first described as using little water).
- Lines of industry routes have a different color from research exchanges and show the direction.
- Besides a fixed amount, the seller can choose to sell only the industry that would otherwise be lost.
- 10 to 15 planets per player as the default galaxy size.
- Colonies are set up by hand and then run themselves by simple rules.
- Events such as discoveries, epidemics or pirate raids create stories without a complex economy.

### Postponed: the central civilization
Noted on the user's request, but to be thought over again later. Do not build any of this before that talk.
- Gifts of credits improve its attitude towards a player. When it turns aggressive, it attacks that player last and perhaps gives technology.
- A strong shield and fixed towers protect it from early attacks from the start.
- Whoever takes its home planet wins at once, even if it has conquered other planets.
- If it conquers the whole galaxy, all players lose.
- Still unclear: whether a late technology that switches off its shield is the path for research. The user was not convinced by the first version of the three paths (fleet, gifts, shield technology).
- Still unclear: whether rivals can see and counter a player's influence on it.

### Open
- How destroyers fare against the three ground troops beyond being weak against ground targets.
- Which technology unlocks the large spaceport.
- How long the takeover of a command centre lasts, and whether several ships speed it up.
- Which activities the player has on the ground, and how large the bonus of a site is.
- Mountains and buildable water do not exist in the terrain yet, as of `8396d41`; water is blocked for buildings. How ground troops cope with buildings in water or lava is open.
- Whether energy can be traded too. So far only industry and research can.
- Between which planets the research line runs when a faction has lost its homeworld.
- How high the limit for bought industry is, for example as a share of the planet's own industry.
- Whether a running route can be ended or its price changed at any time, and what happens to it when the attitude changes.
- Whether a trade route can be disrupted at all, for example by a blockade of one of the planets.
- The default price of industry and research points, and how trade relates to the trading post building.
- Numbers and effects of the faction traits.
- When relations count as settled: only when both sides have chosen neutral or better (suggested), or as soon as one has.
- What ships do on their own while relations are unsettled (suggested: they do not open fire, but defend themselves).
- Whether the game shows a warning at an attack on first contact, and to whom. The user was undecided.
- Whether the warning period is set per match on the start screen or in a configuration file, and whether 30 seconds are enough to prepare a defence. 60 to 90 seconds may be better; to be tested in the game.
- Whether a declaration of war can be withdrawn during the warning period.
- How many neutral factions a match has, and whether they have the traits of their biome's faction.
- Whether the attitude of a computer opponent is fixed at match start or can change, and whether players can see it.
- Whether eliminating all opponents, or conquering the whole galaxy as in `GAME_DESIGN.md`, still counts as a victory.

### Differences from `GAME_DESIGN.md`
- Section 3: planets differ only by richness and base energy there; special sites are new. So are trade routes and research exchange. The rule there that credits cannot speed up construction no longer holds fully: credits can now buy industry, but only from another faction.
- Section 4: only four biomes there; the alien biome of the central planet is new.
- Section 5: faction traits beyond biome tolerance are deferred there; they are now wanted. The three tolerance levels there fit the rule that foreign biomes take more effort.
- Section 2: the spaceport is planned there after 5 to 10 minutes; it should come earlier. Research and building costs in section 11 must be lowered to match.
- Section 8: the central planet and its civilization are missing there.
- Section 11: Infantry is listed there as ground troops for conquest; ground troops now only defend.
- Section 9: neutral planets are mentioned there, but not how neutral factions and computer opponents behave.

## Next steps

1. Push the unpushed work on ships and combat, then correct "Current state".
2. Extend the attack on planets: selectable targets, attackable defence towers, takeover of the command centre. Check the unpushed code first.
3. The user transfers the game concept to `GAME_DESIGN.md` and `ARCHITECTURE.md`.
4. Settle with the user what the player does on the ground in the first ten minutes, and the open points on trade.

## Session log

Newest first; keep about the last five entries.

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
