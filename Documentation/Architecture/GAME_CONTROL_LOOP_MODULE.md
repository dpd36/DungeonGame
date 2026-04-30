# GameControlLoop Module Guide

This folder documents and implements the split runtime orchestration for `GameControlLoop`.

## Responsibility Map

- `GameControlLoop.cpp`
  - Defines cross-unit runtime globals (`g_EntityRegistry`, `g_ComponentManager`, `systemManager`, `g_SystemLoader`, `g_Spawner`).
  - Defines `GameControlLoop` constructor timing bootstrap.

- `GameControlLoop.Init.cpp`
  - Registers ECS systems and runtime dependencies.
  - Wires UI manager, debug console, and initial menu callbacks.

- `GameControlLoop.Input.cpp`
  - Polls SDL events.
  - Routes events to debug console, UI screens, gameplay shortcuts, and pause/inventory flows.

- `GameControlLoop.Loop.cpp`
  - Runs frame loop and fixed-step scheduling.
  - Executes update and render phases.
  - Handles gameplay/UI mode update branches.

- `GameControlLoop.WorldRuntime.cpp`
  - Loads `LoadedGame` into runtime world state.
  - Rebinds world-aware systems and sets camera/lightmap/respawn state.
  - Handles mode helpers and combat hitstop/death checks.

- `GameControlLoop.WorldBuild.cpp`
  - Converts `NewGameOptions` into procedural world generation inputs.
  - Applies biome weights and chest spawn injection.

- `GameControlLoop.Save.cpp`
  - Lists save files.
  - Serializes options/world/entities to JSON snapshot.
  - Deletes save files.

- `GameControlLoop.Load.cpp`
  - Parses JSON snapshots.
  - Applies backward-compatible defaults.
  - Reconstructs world graph, chunks, and spawn requests.

- `GameControlLoop.Lifecycle.cpp`
  - Clears world/runtime state for resets.
  - Performs shutdown cleanup and input unblocking.

## Data Flow

1. `Init` boots systems and menu UI.
2. `Run` drives per-frame loop.
3. `ProcessInput` changes runtime mode/screens.
4. `Update` applies logic and UI updates.
5. `Render` composes world + UI + debug overlays.
6. `Save`/`Load` persist and restore runtime state.
7. `ClearWorld` and `LoadWorld` support full state transitions.
