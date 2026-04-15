# GameControlLoop Architecture  
**DungeonGame Runtime Execution Model**

---

## 1. Overview

`GameControlLoop` is the authoritative runtime conductor of DungeonGame.  
It owns and orchestrates **all real‑time systems**, including:

- ECS registry + component manager  
- Fixed‑step physics  
- Variable‑step gameplay logic  
- Rendering pipeline  
- Runtime spawning  
- UI system (menus, HUD, overlays)  
- Future: audio, scripting, events, particles, lighting, post‑processing  

`GameLoader` builds the static world.  
`GameControlLoop` runs the dynamic world.

---

## 2. Runtime Ownership Model

### GameControlLoop directly owns:

- `UIManager`  
- `Camera`  
- `TilemapCollision`  
- `EntityLoader`  
- `Spawner`  
- `GameMode` state  
- Physics accumulator  
- The main loop  

### SystemManager owns:

- ECS systems (AI, physics, animation, renderer, etc.)  
- But **NOT** UIManager  
- But **NOT** game state  
- But **NOT** input routing  

This separation is intentional and mandatory.

---

## 3. UI System Architecture (Correct Placement)

### UIManager is **NOT** an ECS system.

It is a **runtime overlay system** owned by GameControlLoop.

UIManager responsibilities:

- Manage UI screen stack  
- Handle UI input  
- Freeze gameplay when active  
- Render UI overlays  
- Render UI screens  
- Provide UI → Game messaging  

### UIManager lifecycle:

```
EnterUIMode()
↓
UIManager.PushScreen(...)
↓
UIManager.Update(dt)
UIManager.RenderOverlay()
UIManager.RenderScreens()
↓
UIManager.PopScreen()
↓
If no screens remain → ExitUIMode()
```


### UI rendering order:

1. World (RendererSystem)
2. UI overlay (dark fade)
3. UI screens
4. DebugOverlay
5. Present

### UI input order:

1. SDL events → UIManager  
2. If UI consumes event → stop  
3. Else → gameplay input (InputSystem)

---

## 4. Game Modes

### `GameMode::Gameplay`
- Physics runs  
- Logic systems run  
- UIManager does **not** update  
- ESC enters UI mode  

### `GameMode::UI`
- Physics frozen  
- Logic frozen  
- Rendering continues  
- UIManager updates  
- UIManager handles input  
- ESC pops UI screens  
- If no screens remain → return to Gameplay  

---

## 5. GameControlLoop Responsibilities (Final)

### 5.1 Initialization

- Load world  
- Register ECS systems  
- Inject dependencies  
- Create UIManager  
- Inject InputSystem + RendererSystem into UIManager  
- Prepare camera + tilemap + collision  

### 5.2 Main Loop

```
while running:
ProcessInput()
if Gameplay:
FixedUpdate()
UpdateGameplay()
else if UI:
UpdateUI()
Render()
```


### 5.3 Input

- Poll SDL  
- If UI mode → UIManager handles events  
- If UIManager consumes event → do not forward  
- If ESC in gameplay → EnterUIMode()  

### 5.4 Update

#### Gameplay mode:
- Dynamic spawns  
- ECS logic systems  
- Cleanup destroyed entities  

#### UI mode:
- UIManager.Update(dt)

### 5.5 Render

```
renderer.Clear()
systemManager.UpdateRenderSystems()
if UI mode:
UIManager.RenderOverlay()
UIManager.RenderScreens()
DebugOverlay.Draw()
renderer.Present()
```


---

## 6. Future Runtime Systems (Placement Map)

### Rendering Phase
- Animation  
- Lighting  
- Particles  
- RendererSystem  
- Post‑processing  
- UI overlay  
- UI screens  
- DebugOverlay  

### Logic Phase
- InputSystem  
- NetworkSystem  
- AISystem  
- Movement/Physics  
- Combat/Damage  
- EventSystem  
- ScriptingSystem  
- AudioSystem  
- WeatherSystem  

### UI Phase
- UIManager (Update + Render)  
- Screen transitions  
- UI → Game messaging  

---

## 7. Why UIManager Must NOT Be an ECS System

- UI is not part of world simulation  
- UI must freeze gameplay  
- UI must intercept input before gameplay  
- UI must render after world  
- UI must not run inside ECS logic loops  
- UI screens are not entities  
- UI lifecycle is not ECS lifecycle  

Putting UI in ECS breaks:

- Input routing  
- Rendering order  
- Game mode transitions  
- Screen stack behavior  
- Future UI features (HUD, inventory, dialogue)  

---

## 8. Summary

`GameControlLoop` is the **runtime brain** of DungeonGame.  
UI belongs **here**, not in ECS.  
UIManager is a **runtime overlay system**, not a SystemManager system.  
This architecture ensures:

- Clean separation of UI and gameplay  
- Predictable rendering order  
- Correct input routing  
- Frozen gameplay during UI  
- Expandable UI system (HUD, menus, dialogue, inventory)  
- Future systems (audio, scripting, events) fit cleanly  

This document is the authoritative reference for all future contributors.
