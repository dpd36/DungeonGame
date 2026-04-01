# Dungeon Game

## Description

- We’re working with a team of 5 undergraduate computer science students (Elisee Bamba, Jayden Castruita, Dayton Deatherage, Conan Doyle, Kory Estrada) who will collaborate closely on design, coding, testing, and iteration.
- We’re creating a fast-paced 2D side-scrolling action-roguelite game featuring procedurally generated dungeons, real-time platforming, satisfying combat, random loot, permadeath, and meta-progression unlocks.
- We’re doing it for fellow students, indie game fans, roguelite enthusiasts, and anyone who enjoys challenging, replayable pixel-art platformers.
- We’re doing this to build a highly replayable, addictive game that showcases strong C++ skills while delivering pure fun through tight controls, procedural variety, and rewarding "one more run" gameplay. The impact we hope to make is inspiring more students to dive into game development, demonstrate professional software engineering practices in a team setting, and create something portfolio-worthy that brings joy and excitement to players facing the curse of endless dungeon runs.

## Table of Contents

- [General Info](#general-information)
- [Technologies Used](#technologies-used)
- [Features](#features)
- [Contributions](#contributions)
- [Next Steps](#next-steps-for-sprint-2)
- ➡️ [Architecture Proposal](Documentation/Architecture/ProgramLayout.md)

## General Information

![Example screenshot](https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/588650/ss_7bde51ea6c8f6289e85ea1d8c1c941e1f8bfee91.1920x1080.jpg?t=1761123066)

- What’s missing from our project:
  We could use more pixel art expertise or pre-made assets for polish (since we're focusing on code), additional playtesters for balancing difficulty, and perhaps funding for better audio/music tracks.

## Technologies Used

- SDL2 — Core library for window creation, input handling, rendering, and events: [https://www.libsdl.org/](https://www.libsdl.org/)  
- SDL2_image — For loading PNG sprite sheets: [https://www.libsdl.org/projects/SDL_image/](https://www.libsdl.org/projects/SDL_image/)  
- SDL2_ttf — For rendering UI text and fonts: [https://www.libsdl.org/projects/SDL_ttf/](https://www.libsdl.org/projects/SDL_ttf/)  
- SDL2_mixer — For sound effects and background music: [https://www.libsdl.org/projects/SDL_mixer/](https://www.libsdl.org/projects/SDL_mixer/)  
- CMake — Build system for cross-platform compilation and asset management: [https://cmake.org/](https://cmake.org/)  
- Custom C++ (C++17/20 features) for game logic, physics (AABB collisions), procedural generation (cellular automata + chunk stitching), animations, and state machines.  
- Optional: Dear ImGui for debug tools, JSON (e.g., nlohmann/json) for data-driven weapon/monster configs.

## Features

- Player Real-Time Movement & Platforming  

  - What it does: Handles run, sprint, variable jump height, dash (with brief invulnerability), coyote time, and jump buffering for responsive controls.  
  - Who or what uses it: The player character — core input and physics system that makes the game feel good to control.

  - User Story 1: As a player I would like precise real-time movement including running, variable-height jumping, dashing, and basic physics so that I can fluidly navigate the dungeon, perform satisfying platforming, and feel in full control during runs.
    - Acceptance Criteria:
      - The player can move left/right at consistent speeds with acceleration/deceleration for smooth feel.
      - Jumping supports variable height (hold longer = higher jump) with gravity applied realistically.
      - Dash mechanic provides short burst of speed + brief invulnerability frame (e.g., 0.3–0.5s).
      - Coyote time (0.1–0.2s grace period after leaving ground) and jump buffering (input forgiveness ~0.15s) prevent frustrating missed jumps.
      - Player sprite flips direction correctly and plays run/idle/jump/dash animations (placeholder frames OK).
      - No clipping through solid tiles; player stops cleanly at walls/floors/ceilings.

  - User Story 2: As a game developer I would like a modular player state machine and input handling system so that I can easily add new movement abilities (e.g., double-jump, wall-slide) later without rewriting core code.
    - Acceptance Criteria:
      - Player uses a finite state machine (e.g., Grounded, Jumping, Dashing, Falling) with clear transitions.
      - Input is polled/processed in a dedicated InputHandler class, supporting rebinding in future.
      - Movement/physics use velocity + acceleration vectors with fixed timestep to avoid frame-rate dependency.
      - Debug mode (ImGui or key toggle) displays current state, velocity, and on-ground status.
      - All movement code is unit-testable (e.g., mock input to test jump height, dash distance).
      - Adding a new ability (e.g., double-jump flag) requires minimal changes (e.g., one new state/transition).

- Basic Melee Combat & Enemy AI  
  - What it does: Implements simple sword attacks (with combos), collision-based damage, and basic enemy behaviors (patrol + attack when in range).  
  - Who or what uses it: Player and enemies — enables core combat loop and risk/reward in exploration.

  - User Story 3: As a player, I want to perform melee attacks against enemies so that I can defeat them, survive longer, and progress further into the dungeon.
    - Acceptance Criteria:
      - Pressing the attack key triggers a melee attack animation and hitbox in the direction the player is facing.
      - Enemies take damage when inside the attack hitbox and lose health correctly.
      - Enemies are defeated and removed when their health reaches zero.
      - The player cannot spam attacks infinitely; a cooldown or timing system limits attack frequency.
      - Attacks only affect enemies within range and do not deal damage through walls or from unrealistic distances.

  - User Story 4: As a player, I want attacks to chain into combos, enemies to react to hits, and combat to include visual feedback and loot, so that fighting feels satisfying, responsive, and rewarding.
    - Acceptance Criteria
      - The player can perform attack combos, chaining at least 2–3 hits in sequence, with combos resetting if timed out.
      - Enemies respond to attacks with knockback and cannot pass through walls or floors.
      - Enemies can deal damage to the player, and the player receives clear visual feedback when hit.
      - Hit effects appear at the point of impact and disappear cleanly after a short duration.
      - Enemies die properly when health reaches zero, are removed from active gameplay, and optionally drop loot.

- Procedural Chunk-Based Level Generation  
  - What it does: Generates connected side-scrolling level chunks using simple cellular automata or template stitching to create platforms, walls, vertical drops, and an exit door at the far right.  
  - Who or what uses it: The game world / player — provides fresh layouts every run; used by the rendering and camera systems.

  - User Story 5: As a player, I want each dungeon run to generate unique platforming chunks so that every playthrough feels fresh, unpredictable, and re-playable.
    - Acceptance Criteria
      - Level is composed of multiple horizontal “chunks” stitched together.
      - Each chunk contains platforms, walls, gaps, and hazards in varied arrangements.
      - No impossible jumps or unavoidable death pits are generated.
      - Chunks connect seamlessly with no gaps or overlaps.
      - A guaranteed path exists from the start to the exit.
      - Level generation completes in < 1 second on a typical machine.
      - Seed-based generation allows reproducible layouts for debugging.

  - User Story 6: As a game developer, I want a modular level generation pipeline so that we can easily add new chunk types, biomes, hazards, and difficulty scaling without rewriting core generation code.
    - Acceptance Criteria
      - Level generation is split into clear stages (e.g., seed → chunk selection → chunk generation → stitching → validation).
      - Adding a new chunk type requires only adding a new template or generator class.
      - Difficulty scaling (e.g., more gaps, more verticality) can be adjusted via config values.
      - Level generator exposes debug info (seed, chunk list, failure reasons).
      - Generator can run in “preview mode” to print or visualize chunk layouts.
      - No hard‑coded tile values; uses data‑driven configuration.

- Tile-Based Rendering & Scrolling Camera  
  - What it does: Renders a tile map from generated data with parallax background layers and a camera that follows the player smoothly.  
  - Who or what uses it: The visual engine — makes the dungeon feel alive and side-scrolling.

  - User Story 7: As a player, I would like the camera to smoothly follow my character so that gameplay feels fluid and immersive.

  - User Story 8:

- Simple Permadeath & Score Tracking  
  - What it does: Tracks player depth, kills, and basic score; on death, reset to main menu with high-score display.  
  - Who or what uses it: Player and leaderboard — provides roguelite replay motivation and end-of-run feedback.

  - User Story 9:

  - User Story 10:

## Contributions

---

## Sprint 1

---

- **Dayton Deatherage:** "Worked on the initial Player class, the initial Finite State Machine, the initial Input Handling class, and the initial Enemy Health and Damage Handling class."
  - Jira Task: SCRUM-7: Design & Setup Player Movement Architecture (Design + Initial Implementation)
    - [SCRUM-7](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-7), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-7-player-movement-architecture/)
  - Jira Task: SCRUM-12: Design & Implement Finite State Machine Skeleton (Design + Initial Implementation)
    - [SCRUM-12](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-12), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-12-task-1-implement-finite-state/)
  - Jira Task: SCRUM-13: Create Dedicated InputHandler Class with Rebindable Controls (Implementation – Input Layer)
    - [SCRUM-13](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-13), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-13-task-2-create-dedicated-inputha/)
  - Jira Task: SCRUM-20: Enemy Health & Damage Handling
    - [SCRUM-20](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-20), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-20-task-3-enemy-health-damage/)

---

- **Elisee Bamba:** Contributed to the implementation and improvement of the core player movement system, physics architecture, and basic enemy combat behavior for the dungeon game.
  - Jira Task: Scrum-8: Task 2: Implement Horizontal Running + Acceleration/Deceleration (Implementation – Ground Movement)
    - [SCRUM-8](https://cs3398-io-s26.atlassian.net/browse/SCRUM-8), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-8-task-2-implement-horizontal-runn/)
  - Jira Task: Scrum-14: Task 3: Refactor Movement/Physics to Fixed Timestep + Velocity/Acceleration (Implementation – Core Physics)
    - [SCRUM-14](https://cs3398-io-s26.atlassian.net/browse/SCRUM-14),[Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/branch/SCRUM-14-task-3-refactor-movement-physic)
  - Jira task: Scrum-41: Task 9: Enemy Attack Patterns
    - [Scrum-41](https://cs3398-io-s26.atlassian.net/browse/SCRUM-41),[Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-41-task-9-enemy-attack-patterns/)

---

- **Jayden Castruita:** "I helped build the foundation for the team to work on, I implemented the dash mechanic, added the basic attack input, worked on the death loot that enemies drop when killed by the user, and refactored the attack files."
  - Jira Task: Task 1: Building The Foundation
  -[SCRUM-59](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-59), [Bitbucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-59-task-1-building-the-foundation)
  -[SCRUM-80](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-80), [Bitbucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-80-task-2-refactor-attack-system)
  -[SCRUM-18](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-18), [Bitbucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-18-task-1-basic-melee-attack-input)
  -[SCRUM-10](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-10), [Bitbucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-10-task-4-implement-dash-mechanic-)

---

- **Kory Estrada:** "Worked on the Attack Hitbox System, Creating and initializing Jump Controller and jumping timers and lastly created a Test file making checking variables and game mechanics faster"
  - Jira Task: SCRUM-19: Attack Hitbox System
      -[SCRUM-19](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-19), [BitBucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-19-task-2-attack-hitbox-system)
  - Jira Task: SCRUM-9: Add Jumping, Variable Height, Gravity, Coyote Time & Jump Buffering
      -[SCRUM-9](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-9), [BitBucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-9-task-3-add-jumping-variable-height)
  - Jira Task: SCRUM-16: Add Unit Tests for Movement Behaviors + Demonstrate Extensibility
      -[SCRUM-16](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-16), [BitBucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-16-task-5-add-unit-tests-for-movem)

---

- **Conan Doyle:** "Worked on Player FSM architecture, combat integration, tile collision foundations, and build system stabilization."

  - **Jira Task: SCRUM‑21 – Combat Animation & Direction Handling**  
    - [SCRUM‑21](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-21),  
        [BitBucket Branch](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-21-combat-animation-direction)  
    - Summary: Implemented correct facing‑direction logic and attack animation handling so the player’s combat visuals update consistently.

  - **Jira Task: SCRUM‑11 – Basic AABB Tile Collision & Penetration Resolution**  
    - [SCRUM‑11](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-11),  
        [BitBucket Commit](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/4449d0666a84d9adff1bf7c2dd9c752512a57118)  
    - Summary: Added simple AABB tile collision so the player cannot walk through walls and is pushed out of overlapping tiles. (Branch merged and removed.)

  - **Jira Task: SCRUM‑87 – Stabilize Player Subsystem After Merge Issues**  
    - [SCRUM‑87](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-87),  
        [BitBucket Branch](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/scrum-87)  
    - Summary: Extracted all FSM logic from a bloated Player.cpp into proper standalone files (PlayerFSM, PlayerState, state classes). Cleaned up Player.cpp/.h, fixed includes, removed outdated code, and updated CMakeLists.txt.

  - **Jira Task: SCRUM‑89 – Player FSM Attacking State Integration**  
    - [SCRUM‑89](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-89),  
        [BitBucket Branch](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-89-fsm-attacking-integration)  
    - Summary: Implemented a full Attacking state in the Player FSM. Movement locks during attacks, hitboxes flip based on direction, and timing is driven by the CombatComponent.

  - **Jira Task: SCRUM‑64 – Define Tile Collision Properties (Partial)**  
    - [SCRUM‑64](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-64),  
        [BitBucket Branch](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/feature/SCRUM-64-define-tile-collision-properties)  
    - Summary: Added support for tile collision types (solid, non‑solid, etc.) and updated the Tilemap system to store this metadata.

  - **Additional Descriptions for Work (Included in SCRUM‑87 / SCRUM‑89):**  
    - Built the core PlayerFSM system controlling all player state transitions.  
    - Implemented all individual player states (Grounded, Jumping, Falling, Dashing, Attacking).  
    - Cleaned up Player.cpp/.h so movement and input now flow through the FSM.  
    - Updated MoveInput.h so movement rules depend on the current state.  
    - Added a debug logging system to show the active state during testing.  
    - Updated main.cpp to initialize and run the FSM.  
    - Updated CMakeLists.txt to include all new FSM files.

---

## Next Steps for Sprint 2

- Refactor directory structure and code to better follow SRP & OCP.
- Implement start game menu screen.
- Tile map builder implementation.
- Build inventory and item systems.
- Continue refining player/enemy attacking, health and death systems.

## Sprint 2

---

- **Dayton Deatherage:** "Worked on the initial Player class, the initial Finite State Machine, the initial Input Handling class, and the initial Enemy Health and Damage Handling class."
  - Jira Task: SCRUM-25: Implement Enemy Attacks & Player Damage
    - [SCRUM-25](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-25), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-25-task-7-implement-enemy-attacks/)
  - Jira Task: SCRUM-28: Define Chunk Data Structure
    - [SCRUM-28](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-28), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-28-task-1-define-chunk-data-struct/)
  - Jira Task: SCRUM-32: Add Seed-Based Generation Toggle
    - [SCRUM-32](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-32), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-32-task-5-add-seed-based-generatio/)

---

- **KORY ESTRADA** "Worked on Attack Combo System and Combat Feedback Knockback."
  -Jira Task: SCRUM-24: Attack Combo System
    -[SCRUM-24](https://cs3398-io-s26.atlassian.net/browse/SCRUM-24), [Bitbucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-24-task-6-attack-combo-system)
  -Jira Task: SCRUM-22: Combat Feedback Knockback
    -[SCRUM-23](https://cs3398-io-s26.atlassian.net/browse/SCRUM-22), [Bitbucket](https://bitbucket.org/cs3398-io-s26/%7Bece578ba-bea4-42cf-95e5-afcb37d3998c%7D/branch/SCRUM-22-task-5-combat-feedback-knockback)



---
- **ELISEE BAMBA:** Worked on Pause Menu, Level Generator, difficulty scaling, TileMap and Type, Playability validation pass. 
 - Jira Task: SCRUM-103: Add Pause Menu
  - [SCRUM-103](https://cs3398-io-s26.atlassian.net/browse/SCRUM-103), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-103-task-2-add-pause-menu/)
- Jira Task: SCRUM-34: Create Level Generator Class with Modular Pipeline Stages
  - [SCRUM-34](https://cs3398-io-s26.atlassian.net/browse/SCRUM-34), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-34-task-1-create-level-generator-c/)
- Jira Task: SCRUM-36: Add Difficulty Scaling Parameters
  - [SCRUM-36](https://cs3398-io-s26.atlassian.net/browse/SCRUM-36), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-36-task-3-add-difficulty-scaling-p/)
- Jira Task: SCRUM-40: Design Tile Data Structure (TileMap + Tile Types)
  - [SCRUM-40](https://cs3398-io-s26.atlassian.net/browse/SCRUM-40), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-40-task-1-design-tile-data-structu/)
- Jira Task: SCRUM-31: Add Playability Validation Pass
  - [SCRUM-31](https://cs3398-io-s26.atlassian.net/browse/SCRUM-31), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-31-task-4-add-playability-validati/)

----

  - **JAYDEN CASTRUITA:** Worked on Pause Menu, Level Generator, difficulty scaling, TileMap and Type, Playability validation pass. 
 - Jira Task: SCRUM-103: Add Pause Menu
  - [SCRUM-27](https://cs3398-io-s26.atlassian.net/browse/SCRUM-27), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-27-task-8-enemy-death-loot-drops)
- Jira Task: SCRUM-34: Create Level Generator Class with Modular Pipeline Stages
  - [SCRUM-101](https://cs3398-io-s26.atlassian.net/browse/SCRUM-101), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-101-add-main-menu)
- Jira Task: SCRUM-36: Add Difficulty Scaling Parameters
  - [SCRUM-168](https://cs3398-io-s26.atlassian.net/browse/SCRUM-168), [Bitbucket] (https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-168-refactor-main-menu-code)

----

- **CONAN DOYLE:** "Worked on engine architecture, rendering systems, tilemap/tileset pipeline, collision systems, world‑loading, and full engine stabilization."

  - **Jira Task: SCRUM‑29 — Implement Chunk Templates**  
    - [SCRUM‑29](https://cs3398-io-s26.atlassian.net/browse/SCRUM-29)  
    - **Commits:**  
      <span>[Bitbucket‑commit eb0c130](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/eb0c130), [Bitbucket‑commit b3e8c6c](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/b3e8c6c), [Bitbucket‑commit 4aba8c8](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/4aba8c8), [Bitbucket‑commit 1ac6285](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/1ac6285), [Bitbucket‑commit de43812](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/de43812), [Bitbucket‑commit e0ddf7a](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/e0ddf7a), [Bitbucket‑commit a6c3e2c](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/a6c3e2c), [Bitbucket‑commit 1f6d073](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/1f6d073), [Bitbucket‑commit d95f681](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/d95f681), [Bitbucket‑commit b516f92](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/b516f92), [Bitbucket‑commit ba02207](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/ba02207), [Bitbucket‑commit f479be9](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/f479be9), [Bitbucket‑commit e6ffda0](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/e6ffda0), [Bitbucket‑commit 1be2050](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/1be2050), [Bitbucket‑commit 3fa1fb6](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/3fa1fb6), [Bitbucket‑commit fb8ea9c](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/fb8ea9c), [Bitbucket‑commit 7f7687d](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/7f7687d), [Bitbucket‑commit 80a40d2](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/80a40d2), [Bitbucket‑commit 899aa5b](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/899aa5b), [Bitbucket‑commit 0f43b83](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/0f43b83), [Bitbucket‑commit b392607](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/b392607), [Bitbucket‑commit 81dd140](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/81dd140), [Bitbucket‑commit 15da535](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/15da535)</span>

  - **Jira Task: SCRUM‑43 — Implement Tile Rendering**  
    - [SCRUM‑43](https://cs3398-io-s26.atlassian.net/browse/SCRUM-43)  
    - **Commits:**  
      <span>[Bitbucket‑commit f892c42](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/f892c42), [Bitbucket‑commit 1626777](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/1626777), [Bitbucket‑commit 5405a81](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/5405a81)</span>

  - **Jira Task: SCRUM‑64 — Tile Collision Properties & Collision System**  
    - [SCRUM‑64](https://cs3398-io-s26.atlassian.net/browse/SCRUM-64)  
    - **Commits:**  
      <span>[Bitbucket‑commit 2ea715b](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/2ea715b), [Bitbucket‑commit 5a193f3](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/5a193f3), [Bitbucket‑commit 92a3db6](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/92a3db6), [Bitbucket‑commit 3d6b409](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/3d6b409), [Bitbucket‑commit a1cac44](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/a1cac44), [Bitbucket‑commit bf96aa7](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/bf96aa7), [Bitbucket‑commit dc43ce8](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/dc43ce8), [Bitbucket‑commit 9d058d7](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/9d058d7), [Bitbucket‑commit 2b935bc](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/2b935bc), [Bitbucket‑commit fa9d7c8](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/fa9d7c8), [Bitbucket‑commit b3c001f](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/b3c001f), [Bitbucket‑commit 84c3ba7](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/84c3ba7)</span>

  - **Jira Task: SCRUM‑119 — Create New Engine/Game Architecture**  
    - [SCRUM‑119](https://cs3398-io-s26.atlassian.net/browse/SCRUM-119)  
    - **Commits:**  
      <span>[Bitbucket‑commit 253d9d8](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/253d9d8)</span>

  - **Jira Task: SCRUM‑120 — Rendering Pipeline, Tilemap Overhaul, GameControlLoop Migration**  
    - [SCRUM‑120](https://cs3398-io-s26.atlassian.net/browse/SCRUM-120)  
    - **Commits:**  
      <span>[Bitbucket‑commit fbcdabe](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/fbcdabe), [Bitbucket‑commit 7714a54](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/7714a54), [Bitbucket‑commit dca2287](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/dca2287), [Bitbucket‑commit 21a087c](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/21a087c), [Bitbucket‑commit 198cf81](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/198cf81), [Bitbucket‑commit 5483afb](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/5483afb), [Bitbucket‑commit 9f64649](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/9f64649), [Bitbucket‑commit 44148c4](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/44148c4), [Bitbucket‑commit 4156a9e](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/4156a9e), [Bitbucket‑commit 7cb0ed1](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/7cb0ed1), [Bitbucket‑commit 772efe3](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/772efe3), [Bitbucket‑commit 8b2269c](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/8b2269c), [Bitbucket‑commit b7db932](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/b7db932)</span>

  - **Jira Task: SCRUM‑130 — Implement Tileset Loading**  
    - [SCRUM‑130](https://cs3398-io-s26.atlassian.net/browse/SCRUM-130)  
    - **Commits:**  
      <span>[Bitbucket‑commit 88c6bd3](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/88c6bd3), [Bitbucket‑commit e62351c](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/e62351c), [Bitbucket‑commit 35244e1](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/35244e1), [Bitbucket‑commit 4cc7803](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/4cc7803), [Bitbucket‑commit 17ff41a](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/17ff41a), [Bitbucket‑commit b6ac2a3](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/b6ac2a3)</span>

  - **Jira Task: SCRUM‑131 — Implement TextureManager Loading**  
    - [SCRUM‑131](https://cs3398-io-s26.atlassian.net/browse/SCRUM-131)  
    - **Commits:**  
      <span>[Bitbucket‑commit 0eba9a3](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/0eba9a3)</span>

  - **Jira Task: SCRUM‑132 — Tilemap/Tileset Loading + Tile Rendering Integration**  
    - [SCRUM‑132](https://cs3398-io-s26.atlassian.net/browse/SCRUM-132)  
    - **Commits:**  
      <span>[Bitbucket‑commit b7b504e](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/b7b504e), [Bitbucket‑commit 9e8a6c7](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/9e8a6c7), [Bitbucket‑commit bfa20a9](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/bfa20a9), [Bitbucket‑commit df53c27](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/df53c27)</span>

  - **Jira Task: SCRUM‑133 — Update Player Movement & Rendering Integration**  
    - [SCRUM‑133](https://cs3398-io-s26.atlassian.net/browse/SCRUM-133)  
    - **Commits:**  
      <span>[Bitbucket‑commit 4cc237b](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/4cc237b)</span>

  - **Jira Task: SCRUM‑135 — Engine Stabilization & Runtime Validation**  
    - [SCRUM‑135](https://cs3398-io-s26.atlassian.net/browse/SCRUM-135)  
    - **Commits:**  
      <span>[Bitbucket‑commit e0878c1](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/e0878c1), [Bitbucket‑commit d5e47c5](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/d5e47c5), [Bitbucket‑commit 3b30136](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/3b30136), [Bitbucket‑commit 55c7e99](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/55c7e99), [Bitbucket‑commit e32c4f4](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/e32c4f4), [Bitbucket‑commit df8a9df](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/df8a9df), [Bitbucket‑commit 7f380eb](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/7f380eb), [Bitbucket‑commit 0e09fb4](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/0e09fb4), [Bitbucket‑commit 5bf2597](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/5bf2597), [Bitbucket‑commit a2f21d0](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/a2f21d0), [Bitbucket‑commit 66a19d0](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/66a19d0), [Bitbucket‑commit 2ab21ca](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/2ab21ca), [Bitbucket‑commit da5773a](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/da5773a), [Bitbucket‑commit e702daf](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/e702daf), [Bitbucket‑commit eb5afdb](https://bitbucket.org/cs3398-io-s26/dungeongame/commits/eb5afdb)</span>

----

**Summary:**  
Massive stabilization pass: Renderer refactor, GameControlLoop overhaul, Collision fixes, SpawnSafetySystem, DebugOverlay updates, Item/Enemy system cleanup, RendererConfig finalization, and full runtime validation.

---

### Sprint 2 Summary  
Delivered the engine architecture, rendering pipeline, tilemap/tileset pipeline, collision system, game loop, texture/tileset loaders, debug/logging systems, and full runtime stabilization. This work forms the backbone of the DungeonGame engine going into Sprint 3.

----

## Sprint 3 – Next Steps

For the next sprint, We will focus on deeper engine modernization and preparing the codebase for scalable gameplay systems. Our planned work includes:

- **Begin migration to an Entity–Component–System (ECS) architecture**  
  - Decouple gameplay logic from monolithic classes  
  - Introduce component-based data structures (Transform, Sprite, Physics, AI, Health, etc.)  
  - Implement a minimal Systems layer (RenderSystem, PhysicsSystem, CollisionSystem, AnimationSystem)  
  - Ensure deterministic update ordering and clean separation of responsibilities

- **Add support for layered tilemaps**  
  - Implement multi‑layer rendering (background, midground, foreground)  
  - Update TilemapLoader to parse layered JSON tilemaps  
  - Integrate layers into TileRenderer with correct draw ordering  
  - Prepare for biome‑based decorative layers and parallax effects

- **Expand animation system**  
  - Add data‑driven animation definitions (frame timing, sequences, transitions)  
  - Integrate animation playback into the Renderer and ECS Sprite/Animation components  
  - Replace hardcoded animation logic in Player and Enemy classes  
  - Support directional animations and state‑based transitions

- **Isolate core game loop responsibilities**  
  - Ensure each subsystem handles exactly one responsibility  
  - Move remaining logic out of GameControlLoop into dedicated systems  
  - Improve testability and reduce cross‑module coupling  
  - Prepare the engine for future features like AI, combat, and item systems

- **Additional improvements**  
  - Add validation tests for tilemaps, tilesets, and animation data  
  - Improve error reporting and logging for asset loading  
  - Begin documenting the ECS migration and subsystem boundaries

These steps will move the engine toward a scalable, maintainable architecture suitable for larger gameplay features in future sprints.
