# <span style="color:#1E90FF">Program Layout</span>

## <span style="color:#1E90FF">Table of Contents</span>

1. [Overview](#overview)
2. [Architectural Goals](#architectural-goals)
3. [Directory Structure](#directory-structure)
4. [Engine/Game Architecture Diagram](#enginegame-architecture-diagram)
5. [Game Loop Diagram](#game-loop-diagram)
6. [Per‑Frame Subsystem Order](#per-frame-subsystem-order)
7. [Subsystem Responsibilities](#subsystem-responsibilities)
8. [Rules of the Architecture](#rules-of-the-architecture)
9. [Dependency Boundaries](#dependency-boundaries)

---


## <span id="overview" style="color:#1E90FF">1. Overview</span>

This document defines a preposed architecture of the DungeonGame codebase.
It would establish the directory layout, subsystem responsibilities, update order, and strict boundaries between the Engine layer and the Game layer.

The goal is to ensure clarity, maintainability, and predictable behavior as the project grows.

---

## <span id="architectural-goals" style="color:#1E90FF">2. Architectural Goals</span>

- Separate ENGINE code from GAME code
- Prevent SDL, JSON, and file I/O from leaking into gameplay logic
- Ensure deterministic update order every frame
- Make subsystems modular, testable, and replaceable
- Provide a clear mental model for new contributors
- Reduce merge conflicts by isolating responsibilities
- Enable future expansion (UI, audio, AI, physics) without rewrites

---

## <span id="directory-structure" style="color:#1E90FF">3. Directory Structure</span>

```tree
src/
├── Engine/
│   ├── Core/
│   │   ├── GameLoop.h
│   │   ├── GameLoop.cpp
│   │   ├── Time.h
│   │   ├── Time.cpp
│   │   ├── SDLWrapper.h
│   │   └── SDLWrapper.cpp
│   │
│   ├── Input/
│   │   ├── InputSystem.h
│   │   └── InputSystem.cpp
│   │
│   ├── Rendering/
│   │   ├── Renderer.h
│   │   ├── Renderer.cpp
│   │   ├── TextureManager.h
│   │   ├── TextureManager.cpp
│   │   ├── Camera.h
│   │   └── Camera.cpp
│   │
│   ├── Resources/
│   │   ├── AssetLoader.h
│   │   ├── AssetLoader.cpp
│   │   ├── DebugConfigLoader.h
│   │   └── DebugConfigLoader.cpp
│   │
│   ├── Physics/
│   │   ├── CollisionSystem.h
│   │   ├── CollisionSystem.cpp
│   │   ├── TilemapCollision.h
│   │   └── TilemapCollision.cpp
│   │
│   └── Debug/
│       ├── DebugOverlay.h
│       ├── DebugOverlay.cpp
│       ├── FSMLog.h
│       └── FSMLog.cpp
│
├── Game/
│   ├── Player/
│   │   ├── Player.h
│   │   ├── Player.cpp
│   │   └── PlayerFSM/
│   │       ├── PlayerState.h
│   │       ├── PlayerGroundedState.cpp
│   │       ├── PlayerJumpingState.cpp
│   │       └── ... (other states)
│   │
│   ├── World/
│   │   ├── Tilemap.h
│   │   ├── Tilemap.cpp
│   │   ├── Chunk.h
│   │   └── Chunk.cpp
│   │
│   └── Systems/
│       ├── EnemySystem.h
│       ├── EnemySystem.cpp
│       ├── LevelSystem.h
│       └── LevelSystem.cpp
│
└── main.cpp
```
---

## <span id="enginegame-architecture-diagram" style="color:#1E90FF">4. Engine/Game Architecture Diagram</span>


```
┌──────────────────────────────────────────────────────────────┐
│                           main.cpp                           │
│                 (creates GameLoop and Game)                  │
└──────────────────────────────────────────────────────────────┘
                               │
                               ▼
                     ┌───────────────────┐
                     │    GameLoop       │
                     │ (Engine/Core)     │
                     └─────────┬─────────┘
                               │
        ┌──────────────────────┼─────────────────────────────┐
        ▼                      ▼                             ▼
┌──────────────┐      ┌────────────────┐            ┌─────────────────┐
│ InputSystem  │      │ Renderer       │            │ Time            │
│ (Engine)     │      │ (Engine)       │            │ (Engine/Core)   │
└──────┬───────┘      └───────┬────────┘            └────────┬────────┘
       │                      │                              │
       ▼                      ▼                              ▼
┌──────────────┐      ┌────────────────┐            ┌─────────────────┐
│ Collision    │      │ AssetLoader    │            │ Debug Systems   │
│ (Engine)     │      │ (Engine)       │            │ (Engine/Debug)  │
└──────┬───────┘      └───────┬────────┘            └────────┬────────┘
       │                      │                              │
       ▼                      ▼                              ▼
┌──────────────────────────────────────────────────────────────┐
│                           Game Layer                         │
│  PlayerFSM, Player, Tilemap, Enemies, LevelSystem, etc.      │
└──────────────────────────────────────────────────────────────┘
```

---

## <span id="game-loop-diagram" style="color:#1E90FF">5. Game Loop Diagram</span>
```
┌──────────────────────────────────────────────┐
│                GameLoop::Run()               │
└──────────────────────────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────┐
        │ Time::UpdateDeltaTime()  │
        └──────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────┐
        │ InputSystem::Poll()      │
        │ (wraps SDL events)       │
        └──────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────┐
        │ Game::Update(dt)         │
        └──────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────────────────────────┐
        │ Inside Game::Update(dt):                     │
        │   - PlayerFSM.Update(dt)                     │
        │   - EnemySystem.Update(dt)                   │
        │   - LevelSystem.Update(dt)                   │
        │   - CollisionSystem.ResolveMovement()        │
        └──────────────────────────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────┐
        │ Renderer::BeginFrame()   │
        └──────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────┐
        │ Game::Render()           │
        └──────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────────────────────────┐
        │ Inside Game::Render():                       │
        │   - Renderer.DrawTilemap()                   │
        │   - Renderer.DrawPlayer()                    │
        │   - Renderer.DrawEnemies()                   │
        │   - DebugOverlay.Draw()                      │
        └──────────────────────────────────────────────┘
                     │
                     ▼
        ┌──────────────────────────┐
        │ Renderer::EndFrame()     │
        └──────────────────────────┘
```

---

## <span id="per-frame-subsystem-order" style="color:#1E90FF">6. Per‑Frame Subsystem Order</span>

| Order | Subsystem       | Purpose                                           |
|-------|------------------|---------------------------------------------------|
| 1     | Time             | Compute delta time                                |
| 2     | InputSystem      | Poll SDL events, update input state               |
| 3     | PlayerFSM        | Update player logic based on input & physics      |
| 4     | CollisionSystem  | Resolve movement, grounded state, collisions      |
| 5     | EnemySystem      | Update enemies                                    |
| 6     | LevelSystem      | Update world logic                                |
| 7     | Renderer         | Draw world, player, enemies                       |
| 8     | DebugOverlay     | Draw debug info                                   |
| 9     | Renderer         | Present frame                                     |

---

## <span id="subsystem-responsibilities" style="color:#1E90FF">7. Subsystem Responsibilities</span>

This section defines the purpose and boundaries of each subsystem.  
These responsibilities are critical for preventing architectural drift and ensuring that every contributor knows exactly where code belongs.

---

### 7.1 Engine/Core

- Owns SDL initialization and shutdown  
- Owns the main game loop  
- Provides timing (delta time)  
- Provides platform abstraction  
- Must not contain gameplay logic  

---

### 7.2 Engine/Input

- Wraps SDL input events  
- Exposes clean, game‑friendly input queries  
  - e.g., `IsMoveLeftDown()`, `IsJumpPressed()`  
- Contains no gameplay logic  
- Game code must never call SDL input functions directly  

---

### 7.3 Engine/Rendering

- Wraps SDL rendering  
- Draws sprites, tilemaps, UI, and debug overlays  
- Manages textures and texture lifetimes  
- Manages camera transforms  
- Game code must never call `SDL_RenderCopy` or other SDL rendering APIs  

---

### 7.4 Engine/Resources

- Loads JSON, textures, fonts, and other assets  
- Converts raw files into C++ structures  
- Owns all file I/O  
- Game code must never touch JSON directly  
- Game code must never perform file I/O  

---

### 7.5 Engine/Physics

- Tile collision detection  
- Movement resolution  
- Grounded/falling state detection  
- Provides collision queries to gameplay systems  
- Game code must not manually inspect tilemap arrays  

---

### 7.6 Engine/Debug

- Debug overlay rendering  
- Logging systems (e.g., `FSMLog`)  
- Runtime toggles from `DebugConfig`  
- Must not modify gameplay logic  
- Must not introduce side effects  

---

### 7.7 Game/Player

- Player data and movement intent  
- Player finite state machine (FSM)  
- State transitions and behavior logic  
- No SDL calls  
- No JSON parsing  
- No rendering code  

---

### 7.8 Game/World

- Tilemap and chunk data  
- Level representation  
- No SDL, no JSON, no rendering  

---

### 7.9 Game/Systems

- Enemy behavior  
- Level logic  
- Future systems (AI, items, triggers, etc.)  
- Must use Engine subsystems (Input, Physics, Rendering)  
- Must not bypass Engine boundaries  

---

## <span id="rules-of-the-architecture" style="color:#1E90FF">8. Rules of the Architecture</span>

These rules define how the codebase must be structured.  
They prevent subsystem leakage, reduce merge conflicts, and keep the project maintainable as it grows.

---

### 8.1 Game code must never include SDL headers
- No `#include <SDL.h>`
- No `#include <SDL_image.h>`
- Only Engine code may interact with SDL.

---

### 8.2 Game code must never parse JSON
- All JSON loading must go through:
  - `Engine/Resources/AssetLoader`
  - `Engine/Resources/DebugConfigLoader`
- Gameplay code receives only C++ structs, never raw JSON.

---

### 8.3 Game code must not perform file I/O
- No `ifstream`, `ofstream`, or filesystem calls.
- All file access is owned by Engine/Resources.

---

### 8.4 Game code must not render directly
- No calls to `SDL_RenderCopy`, `SDL_SetRenderDrawColor`, etc.
- All drawing must go through `Engine/Rendering/Renderer`.

---

### 8.5 Game code must not poll input directly
- No calls to `SDL_PollEvent` or `SDL_GetKeyboardState`.
- All input must go through `Engine/Input/InputSystem`.

---

### 8.6 Subsystems must not reach across layers
Examples:
- PlayerFSM → OK to call CollisionSystem  
- PlayerFSM → NOT OK to call Renderer  
- Tilemap → NOT OK to call InputSystem  
- EnemySystem → NOT OK to call SDL  

---

### 8.7 All update logic must flow through `Game::Update`
- No subsystem updates itself outside the main loop.
- Ensures deterministic behavior.

---

### 8.8 All rendering must flow through `Game::Render`
- No subsystem draws itself directly.
- Renderer owns the entire draw pipeline.

---

### 8.9 Engine must not depend on Game
- Engine is reusable and standalone.
- Game layer sits *on top* of Engine, never the other way around.

---

### 8.10 Debug systems must never change gameplay logic
- Debug overlays and logs are read‑only.
- Debug features must not alter game state or physics.


---

## <span id="dependency-boundaries" style="color:#1E90FF">9. Dependency Boundaries</span>

```
Engine/Core
  ├── depends on: SDL
  └── used by: GameLoop

Engine/Input
  ├── depends on: SDL events
  └── used by: PlayerFSM, EnemySystem, LevelSystem

Engine/Rendering
  ├── depends on: SDL renderer
  └── used by: Game::Render

Engine/Resources
  ├── depends on: filesystem, JSON
  └── used by: Tilemap, DebugConfig, Asset loading

Engine/Physics
  ├── depends on: Tilemap data
  └── used by: PlayerFSM, EnemySystem

Game/*
  ├── depends on: Engine subsystems
  └── must not depend on: SDL, JSON, filesystem
```
