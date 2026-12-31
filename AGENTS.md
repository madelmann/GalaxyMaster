# Galaxy Master – Agent Instructions

## Project purpose
Galaxy Master is a space-based real-time strategy game inspired by Anno 1602, with greater emphasis on exploration, expansion, fleets, and combat than on trade or complex production chains. This is a rewrite of an older Delphi 3 project. Treat legacy code as a reference for concepts, formats, and reusable assets—not as an architectural constraint.

## Working rules
1. Read `GAME_DESIGN.md` and `ARCHITECTURE.md` (repository root) before substantial work.
2. Respect **Decided** items. **Proposed** items are suggestions, not requirements. **Open** items are unresolved.
3. Do not silently turn an open question into a major design decision. Ask one focused question when necessary, or make the smallest reversible assumption and document it.
4. Prefer small, incremental changes that keep the project buildable. Avoid speculative frameworks and premature generalization.
5. The first milestone is a small, playable single-player game—not a feature-complete strategy game. It is no throwaway prototype; see "Quality standard" in `CLAUDE.md`.
6. Preserve the existing galaxy view when implementing the planetary view.
7. Inspect `data/` before changing, converting, or reorganizing legacy assets. Preserve useful exported data even if obsolete Delphi editor projects are removed.
8. Keep simulation/game rules independent from SDL and rendering wherever practical.
9. Keep sprite dimensions, logical world geometry, and navigation resolution separate. A 64×64 graphic tile does not automatically define simulation or navigation scale.
10. A reusable pathfinding implementation should work with different navigation contexts; this does not imply one shared grid or coordinate scale for planets and space.
11. Multiplayer with friends is the intended heart of the finished game and is built after the single-player milestone. Do not needlessly prevent it, but do not let speculative networking requirements dominate the design now.
12. A simple rule-based AI is sufficient for an initial opponent.

## Code style
1. Format every changed C++ file in `src/` and `tests/` with the repository's `.clang-format`: `clang-format -i <files>`. Check with `clang-format --dry-run -Werror <files>`.
2. Group includes under these two headings, library includes first, with one blank line between the groups. Leave out a heading that has no includes.
   ```cpp
   // library includes
   #include <SDL3/SDL.h>
   #include <algorithm>

   // project includes
   #include "core/Game.hpp"
   #include "world/Types.hpp"
   ```
3. Library includes use `<...>` (standard library and SDL); project includes use `"..."` with paths relative to `src/`. A `.cpp` file's own header belongs to the project includes.
4. Sort each group alphabetically by hand, uppercase before lowercase (so SDL comes first); clang-format does not sort includes here (`SortIncludes: false`).
5. Name all data members of classes and structs with a leading `m` followed by PascalCase: `mPlanetId`, `mRenderer`. No trailing underscore. Constants keep their `k` prefix (`kMaxBuildQueueLength`); parameters and local variables stay camelCase.
6. In headers, order each visibility section of a class like this: nested types, constants, methods, data members. Group the methods of larger classes by area under headings such as `// --- Camera ---`. Sort groups, methods within a group, and data members alphabetically, ignoring case; sort overloads by their command type.
7. In `.cpp` files, define all methods of a class, and all free functions of a namespace, in plain alphabetical order, regardless of visibility or header groups. Unnamed-namespace helpers come first, after their constants and types; add a forward declaration where one is used before its definition.
8. Keep the fields of plain data structs in their logical order, because they are filled in by position.
9. Do not use asserts in game code.

## Tests
1. Build and run the tests after every change to the rules, AI, input, interface layout or terrain: `cmake --build build && ctest --test-dir build --output-on-failure`.
2. Add checks for new rules to the matching file in `tests/`. Take expected values from the building and technology definitions instead of repeating numbers, so that balancing does not break tests.
3. Make sure that a new check fails when the rule it protects is broken.
4. Source files that work without a window belong to the `galaxy-logic` library in `CMakeLists.txt`, which must not use SDL.

## Collaboration and reporting
Explain significant trade-offs. Before broad changes, summarize intended scope and affected areas. Avoid unrelated refactoring. When finishing, report what changed, assumptions, commands/tests actually run and their results, and remaining limitations. Never claim a successful build/test unless it was actually run successfully.

## Repository context
- Repository: `git@github.com:madelmann/GalaxyMaster.git`
- Development branch reported by the user: `feature/master`
- New C++ source tree: `src/`
- Existing legacy data/assets: `data/`
- Legacy German design notes (reference only): `docs/`
- The old Delphi Planet Editor and Planetmap Editor are no longer intended for continued use. Their useful exported assets/data may still be needed.
