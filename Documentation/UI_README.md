# UI System Overview & Roadmap  
**DungeonGame — UI_README.md**

##  Purpose  
This document defines the **current UI architecture**, the **design principles**, and the **roadmap** for expanding the UI system across future sprints. It ensures all developers follow a unified UI model and prevents fragmentation (e.g., duplicate UI systems).

---

# 1. Current UI Architecture (Sprint 3)

The UI system is now unified under a single, game‑level architecture:

### ✔ UIManager (`Game/UI/UIManager`)
- Manages a **stack** of `UIScreen` instances  
- Drives lifecycle: `OnEnter`, `OnExit`, `OnUpdate`, `OnInput`, `OnRender`  
- Handles `ESC` to close screens  
- Renders a dark transparent overlay  
- Injected dependencies:
  - `ECS::InputSystem`
  - `Game::RendererSystem`

### ✔ UIScreen (`Game/UI/UIScreen`)
- Abstract base class for all UI screens  
- Defines the UI lifecycle contract  
- No SDL exposure  
- No ECS coupling  
- Rendered through `Game::RendererSystem`

### ✔ DummyScreen (`Game/UI/DummyScreen`)
- Test‑only screen for validating:
  - Push/pop behavior  
  - Lifecycle ordering  
  - ESC handling  
  - Update/input/render routing  

### ✔ GameControlLoop Integration
- `UIManager` is owned by `GameControlLoop`  
- UI input is processed **before** gameplay input  
- UI rendering occurs **after** world rendering  
- Overlay drawn using `Engine::Renderer`

---

# 2. Architectural Principles

###  UI is **game‑level**, not engine‑level  
All UI code lives under `Game/UI/`.

###  UIManager is **not an ECS system**  
It is updated manually by `GameControlLoop`.

###  Only the **top screen** is active  
Lower screens are paused but remain in memory.

###  UI screens must be **self‑contained**  
No direct SDL calls  
No direct renderer ownership  
No direct game state mutation without messaging

---

# 3. UI Roadmap (Ordered Implementation Plan)

This is the **official, ordered roadmap** for expanding the UI system.  
Each item builds on the previous one.

---

##  Phase 1 — Foundation (Completed in Sprint 3)

1. **Unified UIManager**
2. **UIScreen base class**
3. **DummyScreen for validation**
4. **Overlay rendering**
5. **ESC handling**
6. **GameControlLoop integration**
7. **RendererSystem + InputSystem injection**
8. **Documentation + architecture audit**

---

##  Phase 2 — Core UI Infrastructure (Next Sprint)

9. **UI Rendering Primitives**
   - Text rendering  
   - Sprite rendering  
   - Panels / 9‑slice  
   - Basic layout helpers  

10. **UI Input Abstraction**
    - Button mapping  
    - Navigation helpers  
    - Focus management  
    - Text input routing  

11. **UI → Game Messaging**
    - Callback system  
    - Event bus  
    - Screen‑to‑game communication  

12. **Mouse Support**
    - Mouse position  
    - Click routing  
    - Hover detection  

13. **Controller Support**
    - D‑pad navigation  
    - Focus ring  
    - Repeat delay  

---

## Phase 3 — UI Screens (Gameplay‑Facing)

14. **PauseMenuScreen**  
15. **SettingsScreen**  
16. **InventoryScreen**  
17. **DialogueScreen**  
18. **HUDScreen** (non‑modal)  
19. **Notification overlays** (non‑modal)  

---

##  Phase 4 — UI Polish & Theming

20. **UI Theme System**
    - Colors  
    - Fonts  
    - Styles  
    - Padding/margins  

21. **UI Animations**
    - Fade in/out  
    - Slide transitions  
    - Button hover animations  

22. **UI Sound Effects**
    - Button click  
    - Menu open/close  
    - Error sounds  

---

##  Phase 5 — Technical Cleanup (Future Sprint)

23. **RendererSystem relocation** (out of `ECS/Systems` folder)  
24. **UI resource loading pipeline**  
25. **UI performance profiling**  
26. **Memory cleanup rules for screens**  
27. **UI test harness & automation**

---

# 4. Future‑Proofing Notes

- `UIManager` must remain the **single source of truth** for UI state.  
- No new UI systems may be created outside this architecture.  
- All UI screens must inherit from `UIScreen`.  
- All UI rendering must go through `RendererSystem`.  
- All UI input must go through `InputSystem`.  
- No SDL calls inside UI screens.  
- No ECS systems should ever manage UI.

---

# 5. Example UI Flow (Pause Menu)

```text
GameControlLoop
    ↓
UIManager.HandleEvent()
    ↓
ESC pressed → Push PauseMenuScreen
    ↓
UIManager.Update()
    ↓
PauseMenuScreen.OnUpdate / OnInput / OnRender
    ↓
ESC pressed → PopScreen()
    ↓
Return to gameplay



---

# 6. Ownership & Lifetime Rules

- UIManager owns the **screen stack**  
- Screens own **their own state**  
- RendererSystem owns **rendering resources**  
- InputSystem owns **input state**  
- GameControlLoop owns **UIManager**  

---

# 7. Contributing Guidelines

- All new UI screens must be placed in `Game/UI/`  
- All screens must inherit from `UIScreen`  
- All screens must implement:
  - `OnUpdate`
  - `OnRender`
- No screen may directly modify gameplay state without messaging  
- No screen may directly access SDL  

---

# 8. Summary

The UI system is now stable, unified, and ready for expansion.  
This roadmap ensures the UI grows in a **controlled, predictable, and maintainable** way across future sprints.

