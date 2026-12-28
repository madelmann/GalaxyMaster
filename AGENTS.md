# Galaxy Master – Agent Instructions

## Project purpose
Galaxy Master is a space-based real-time strategy game inspired by Anno 1602, with greater emphasis on exploration, expansion, fleets, and combat than on trade or complex production chains. This is a rewrite of an older Delphi 3 project. Treat legacy code as a reference for concepts, formats, and reusable assets—not as an architectural constraint.

## Working rules
1. Read `GAME_DESIGN.md` and `ARCHITECTURE.md` (repository root) before substantial work.
2. Respect **Decided** items. **Proposed** items are suggestions, not requirements. **Open** items are unresolved.
3. Do not silently turn an open question into a major design decision. Ask one focused question when necessary, or make the smallest reversible assumption and document it.
4. Prefer small, incremental changes that keep the project buildable. Avoid speculative frameworks and premature generalization.
5. The first goal is a small, playable prototype—not a feature-complete strategy game.
6. Preserve the existing galaxy view when implementing the planetary view.
7. Inspect `data/` before changing, converting, or reorganizing legacy assets. Preserve useful exported data even if obsolete Delphi editor projects are removed.
8. Keep simulation/game rules independent from SDL and rendering wherever practical.
9. Keep sprite dimensions, logical world geometry, and navigation resolution separate. A 64×64 graphic tile does not automatically define simulation or navigation scale.
10. A reusable pathfinding implementation should work with different navigation contexts; this does not imply one shared grid or coordinate scale for planets and space.
11. Multiplayer is a possible future feature, not a current requirement. Do not let speculative networking requirements dominate the initial design.
12. A simple rule-based AI is sufficient for an initial opponent.

## Collaboration and reporting
Explain significant trade-offs. Before broad changes, summarize intended scope and affected areas. Avoid unrelated refactoring. When finishing, report what changed, assumptions, commands/tests actually run and their results, and remaining limitations. Never claim a successful build/test unless it was actually run successfully.

## Repository context
- Repository: `git@github.com:madelmann/GalaxyMaster.git`
- Development branch reported by the user: `feature/master`
- New C++ source tree: `src/`
- Existing legacy data/assets: `data/`
- Legacy German design notes (reference only): `docs/`
- The old Delphi Planet Editor and Planetmap Editor are no longer intended for continued use. Their useful exported assets/data may still be needed.
