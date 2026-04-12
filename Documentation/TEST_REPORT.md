# Stabilization Test Report

## Overview

This report documents crash testing, infinite loop detection, determinism validation, and gameplay/system stabilization performed as part of SCRUM-191.

Testing focused on:

* Engine startup and static test-room runtime path
* Procedural generation via a temporary LevelGenerator determinism harness
* ECS gameplay systems (input, FSM, physics interaction)
* Rendering alignment and sprite grounding consistency
* Camera follow and scrolling validation using a dedicated wide test-room chunk
* AISystem (enemy behavior: idle, patrol, chase, attack)
* AIPatrolComponent (waypoint navigation + local pathing)
* AIVisionComponent (player detection + aggro logic)
* AnimationSelectionSystem (animation state selection for player and AI)
* FacingSystem (direction control for player-controlled entities)

---

## Environment

* Build: Debug
* Branch: SCRUM-191-document-and-fix-any-crashes-i
* Date: 2026-04-09
* Platform: macOS (Apple Silicon)

---

## Systems Under Test

* SystemLoader (asset initialization)
* ChunkRegistry / ChunkTemplate loading
* LevelGenerator (procedural generation pipeline)
* Tilemap construction
* CameraSystem (viewport handling)
* InputSystem (ECS input pipeline)
* EntityStateSystem (FSM gameplay logic)
* PhysicsMovementSystem (movement + gravity)
* MovementSystem (facing + fallback movement)
* Rendering / Sprite alignment pipeline

---

## Issues Found and Resolutions

### 1. Camera Resize Inconsistency

* Type: Inconsistent output (rendering bug)

* Symptom:

  * Game content snapped incorrectly when resizing or switching to fullscreen
  * Scene appeared anchored to old viewport instead of adapting

* Root Cause:

  * CameraSystem used SDL_GetRendererOutputSize() (physical window size)
  * Rendering pipeline operates in logical resolution space

* Fix:

  * Updated camera viewport sizing to use logical resolution:

    ```cpp
    m_renderer->GetLogicalWidth();
    m_renderer->GetLogicalHeight();
    ```

* Result:

  * Rendering now scales correctly with window resizing
  * Camera and world projection remain consistent

---

### 2. Determinism Harness Crash (Tilemap Dimension Mismatch)

* Type: Crash

* Error:

  ```text
  std::runtime_error: Tilemap: Layer height mismatch.
  ```

* Reproduction:

  * Ran LevelGenerator test with:

    ```cpp
    LevelGenerator(736, 384, 23, 12, 32);
    ```

* Root Cause:

  * Mixed coordinate units:

    * Level dimensions passed in pixel-space
    * Chunk templates defined in tile-space (23 x 12)
  * Resulted in invalid layer copy into Tilemap

* Fix:

  * Adjusted test harness to use tile-space dimensions:

    ```cpp
    LevelGenerator(23, 12, 23, 12, 32);
    ```

* Result:

  * Crash eliminated
  * Tilemap builds successfully

---

### 3. Filename Case-Sensitivity Issue (LevelGenerator)

* Type: Runtime inconsistency / file resolution issue

* Symptom:

  * LevelGenerator files were not resolving correctly in certain environments
  * Potential for build or runtime failures depending on filesystem case sensitivity

* Root Cause:

  * Incorrect filename casing:

    * `Levelgenerator.cpp`
    * `Levelgenerator.h`

  * Engine and build system expect exact case match:

    * `LevelGenerator.cpp`
    * `LevelGenerator.h`

  * macOS (default) can be case-insensitive, masking the issue locally

  * Other environments (CI, Linux) are case-sensitive, causing path resolution failures

* Fix:

  * Renamed files to correct casing:

    ```text
    src/Game/World/Generation/Levelgenerator.cpp → LevelGenerator.cpp
    src/Game/World/Generation/Levelgenerator.h   → LevelGenerator.h
    ```

  * No changes to file contents

* Result:

  * Eliminates cross-platform inconsistencies
  * Ensures correct file resolution in case-sensitive environments
  * Prevents potential build/runtime failures in CI or deployment

**Notes:**

* This fix improves portability and reliability across platforms
* Reinforces requirement: filenames must match include paths exactly (case-sensitive)

---

## Gameplay & ECS Stabilization Fixes

### Input System Improvements

**Commit:** fix(input): add alternate attack bindings in ECS input system

* Updated ECS::InputSystem to recognize multiple attack keys:

  * J, X, C, and K
* Confirmed movement already supported:

  * A / D
  * Arrow keys
* Removed redundant single-key attack variable
* Clarified active input path during debugging

**Result:**

* Input pipeline restored and expanded
* Multiple attack bindings now supported
* Eliminated confusion from legacy input remnants

---

### FSM Dash Behavior Fix

**Commit:** fix(fsm): enable dash during airborne states

* Removed early return in air-state logic that blocked dash execution
* Restored ability to:

  * Dash mid-air
  * Dash while holding movement input
* Improved dash direction:

  * Uses input direction when available
  * Falls back to facing direction

**Result:**

* Dash behavior matches pre-ECS functionality
* Eliminates regression introduced during FSM migration

---

### Variable Jump Height Fix

**Commit:** fix(jump): move variable jump cut into EntityStateSystem

* Removed short-hop logic from PhysicsMovementSystem
* Implemented jump-cut in EntityStateSystem:

  * Applied once per jump via `jumpCutApplied` flag
* Ensured reset on jump start
* Increased cut strength for noticeable tap vs hold difference

**Result:**

* Restored variable jump height
* Clear distinction between short hop and full jump
* Correct separation of responsibilities:

  * FSM handles gameplay logic
  * Physics handles integration

---

### Ground Friction / Movement Fix

**Commit:** fix(player): apply strong ground friction when no input is pressed

* Added deceleration logic in `PhysicsMovementSystem::ApplyHorizontalMovement()` when no horizontal input is present
* Player now smoothly decelerates to a stop instead of sliding
* Introduced tunable ground friction value (18.0f)
* Added debug logging for player velocity (entity 1001000)

**Result:**

* Eliminates sliding regression introduced during ECS migration
* Improves responsiveness and control feel for both walking and running

---

### Sprite Alignment & Rendering Fix (Enemies + Player)

**Commit:** fix(rendering): align goblin and player sprites to ground via feet offset + sprite padding

* Adjusted goblin sprite sheets in Aseprite:

  * Added bottom padding
  * Ensured feet align with bottom of frame
* Standardized sprite anchoring:

  * `pivotY = 1.0` (feet-based alignment)

**Component Updates:**

* Goblin:

  * scale set to 1.5
  * feetOffsetFromBottom = 12.0

* Player:

  * feetOffsetFromBottom = 12.0

**Result:**

* Goblin no longer sinks into ground (fixed shin clipping)
* Player and enemy sprites share consistent grounding
* Rendering and collision alignment are visually coherent

**Notes:**

* Establishes engine-wide rule: bottom of sprite frame represents feet
* Avoids collision/physics hacks for visual alignment
* Defines clean asset pipeline requirement for future sprites

---

### Player Sprite Consistency Fix

**Commit:** fix(rendering): align player sprites with padding + scaling

* Adjusted player sprite sheets in Aseprite
* Ensured consistent bottom padding across idle, walk, and run animations
* Standardized visual scale between animation sets

**Result:**

* Eliminates visual popping between animations
* Maintains consistent grounding across all player states

---

### Gameplay Tuning / Playtesting Adjustments

**Commit:** fix(testing): fine tuned player stats + play testing

* Adjusted Barbarian movement parameters for improved gameplay feel:

  * acceleration
  * airControl
  * jumpImpulse
  * dashSpeed
  * dashDuration

**Result:**

* Improved responsiveness and control during gameplay testing
* Better balance between movement, jump arcs, and dash behavior

**Note:**

* Values are iteration-specific and not final tuning targets

---

Perfect — your report is already very strong. We’ll **add a new section under “Gameplay & ECS Stabilization Fixes”** to capture the AI + animation + sprite pipeline fixes (commits 1–6), keeping it consistent with your current style.

---

## AI Movement, Facing, and Animation Stabilization

### AI Patrol Origin Fix

**Commit:** fix(ai): make patrol waypoints relative to spawn origin

* Added origin tracking to `AIPatrolComponent`:

  * `originX`, `originY`, `originInitialized`
* Initialized patrol origin once from entity spawn position
* Converted patrol waypoints from local offsets to world-space targets

**Result:**

* Eliminated startup jitter caused by enemies attempting to path toward world origin (0,0)
* Patrol behavior now occurs relative to spawn position as intended

---

### AI Movement Stabilization

**Commit:** fix(ai): stabilize patrol and chase movement using direct horizontal velocity

* Replaced acceleration-based AI movement (`phys.ax`) with direct velocity control (`phys.vx`)
* Implemented horizontal-only movement for side-scroller gameplay
* Added tolerance thresholds to prevent oscillation near targets
* Cleared residual acceleration each frame to prevent physics interference

**Result:**

* Enemies move smoothly during patrol and chase
* Eliminates rapid left/right oscillation near waypoints and player

---

### AI Facing Ownership Fix

**Commit:** fix(facing): prevent FacingSystem from overriding AI-controlled entities

* Excluded entities with `AIStateComponent` from `FacingSystem`
* Ensured monster facing is controlled exclusively by `AISystem`

**Result:**

* Eliminated direction flicker caused by competing systems
* Stable and consistent east/west facing for enemies

---

### AI Animation Support

**Commit:** feat(animation): add animation support for AI-controlled entities

* Extended `AnimationSelectionSystem` to process all `SpriteComponent` entities
* Added AI-specific animation selection branch using `AIStateComponent`
* Implemented idle/walk animations based on facing direction and velocity

**Result:**

* Enemies now animate correctly instead of defaulting to a static direction
* Visual behavior aligns with movement and facing

---

### Animation Stability Improvements

**Commit:** fix(animation): reduce velocity sensitivity for movement-based animation

* Increased velocity threshold for movement detection
* Reduced sensitivity to small velocity fluctuations

**Result:**

* Reduced animation flicker during slow movement
* Improved visual stability of idle ↔ walk transitions

---

### Sprite Sheet Alignment Fix (Root Cause Resolution)

**Commit:** fix(sprite): align goblin walk animation frames to remove horizontal jitter

* Adjusted goblin walk animation frames in Aseprite
* Realigned sprite positioning within each frame to ensure consistency
* Standardized frame padding and visual anchoring

**Result:**

* Eliminated visual “bouncing” during movement
* Smooth and stable walk animations achieved

**Notes:**

* Root cause was inconsistent sprite alignment across frames, not engine logic
* Establishes requirement for consistent sprite positioning within animation frames
* Reinforces asset pipeline standards for future sprites

---

## Crash / Infinite Loop Testing

### Startup / Runtime Path

* Repeated engine initialization and asset loading tested
* Static room loaded successfully each run

**Result:**

* No crashes observed after fixes
* No infinite loops or hangs detected

---

## Determinism Testing

### Method

* Temporary harness executed after SystemLoader.Initialize(...)
* Same seed run 3 times per test case
* Output compared across runs

---

### Test Case 1

* Biome: Dungeon
* Seed: 12345
* Runs: 3
* Chunk: `test_room_basic`

Result: Identical output across all runs

```text
tilemap=23x12
spawn_count=2
spawn 1001000 @ (7,4)
spawn 1030000 @ (11,7)
```

---

### Test Case 2

* Biome: Dungeon
* Seed: 54321
* Runs: 3
* Chunk: `test_room_basic`

Result: Identical output across all runs

```text
tilemap=23x12
spawn_count=2
spawn 1001000 @ (7,4)
spawn 1030000 @ (11,7)
```

---

### Test Case 3

* Biome: Dungeon
* Seed: 54321
* Runs: 3
* Chunk: `test_room_camera_scroll`

Result: Identical output across all runs

```text
tilemap=46x16
spawn_count=2
spawn 1001000 @ (4,14)
spawn 1030000 @ (11,13)
```

---

### Test Case 4

* Biome: Dungeon
* Seed: 1
* Runs: 3
* Chunk: `test_room_camera_scroll`

Result: Identical output across all runs

```text
tilemap=46x16
spawn_count=2
spawn 1001000 @ (4,14)
spawn 1030000 @ (11,13)
```

---

## Camera Scroll Test Room Validation

A dedicated wide test-room chunk, `test_room_camera_scroll`, was created to validate camera follow and scrolling behavior beyond the bounds of the original small sandbox room.

### Purpose

* Allow the player to move far enough horizontally to test:
  * camera follow
  * camera scrolling
  * traversal beyond the original 800x600 view
  * world-bound behavior during longer movement sequences

### Result

* Camera scrolling works as intended in the dedicated wide room
* Player traversal beyond the original test-room width is handled correctly
* The room successfully serves as a stable camera/scroll validation asset

### Note

The camera-scroll room is a temporary authored testing chunk used until the chunk/biome assembly pipeline is fully functional.

---

## Determinism Analysis

* Same-seed outputs are fully deterministic
* No inconsistencies detected across repeated runs

**Note:**

* Different seeds currently produce identical results because:

  * Only one authored chunk is being selected for each test case
  * Direct spawns are fixed and not randomized
  * Limited content prevents meaningful seed variation

This is expected behavior and does not indicate a defect.

---

## Final Status

* Crashes: Fixed
* Infinite Loops: None found
* Determinism (same seed): Verified
* Rendering Consistency: Fixed
* Input System: Stabilized and expanded
* FSM Behavior: Restored to expected gameplay
* Jump Mechanics: Restored (variable height)
* Ground Movement: Stabilized (no sliding)
* Sprite Alignment: Standardized
* Gameplay Feel: Improved via tuning
* Camera Scrolling: Verified in dedicated wide test room

---

## Conclusion

All discovered crashes, regressions, and inconsistencies were successfully resolved.

The system:

* Initializes reliably
* Does not hang or crash under tested conditions
* Produces deterministic results for fixed seeds
* Maintains correct gameplay behavior across ECS systems
* Renders entities consistently with proper grounding
* Provides responsive and stable player movement
* Supports correct camera follow and scrolling in both small and extended test spaces

The engine is now stable across core runtime systems and ready for further feature development and content expansion.
