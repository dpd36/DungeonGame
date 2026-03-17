# Sprint 2 Architecture Re‑Evaluation

## Purpose
This document identifies Sprint 2 items that are blocked by missing prerequisites and proposes a corrected order of work. The goal is to reduce rework and keep development aligned with stable architecture.

---

## 1. Items Currently in Sprint 2 That Are Blocked

### STORY: SCRUM‑42 — Player Animation System
Blocked because the following systems do not exist:
- SpriteData (JSON metadata)
- Animation definitions
- Frame timing
- Animation state machine
- Hitbox metadata
- Asset pipeline for sprites

Animation cannot be implemented until these prerequisites exist.

---

### STORY: Enemy AI / Behavior
Blocked because the current enemy architecture is monolithic:
- Enemy handles logic, movement, rendering, and attacking internally
- No EnemyStateMachine
- No data‑driven enemy definitions
- No centralized collision system

AI cannot be layered on top of this structure.

---

### STORY: Combat Expansion
Blocked due to missing systems:
- Hitboxes
- Damage system
- Animation events
- Collision layers
- Enemy health system

Combat cannot expand until these foundations exist.

---

### STORY: Procedural Generation Enhancements
Blocked because:
- TileType migration incomplete
- LevelGenerator mid‑refactor
- No chunking
- No unified collision integration

Enhancing generation now risks rework.

---

### STORY: UI / HUD / XP / Stats
Blocked because:
- Combat not finalized
- Enemy health not implemented
- Player stats not defined
- Leveling system not started

UI depends on systems that do not exist.

---

## 2. Foundational Problems Causing These Blockers

### TASK: Hardcoded Values
Examples: movement speed, tile size, attack keys.  
These must be moved into config files before tuning or balancing can occur.

### TASK: Enemy “God Object”
Enemy currently updates, moves, attacks, renders, and checks collisions internally.  
This must be split into:
- EnemySystem (logic)
- RenderSystem (drawing)
- CollisionSystem (physics)
- EnemyStateMachine (behavior)

### TASK: Input System Not Centralized
Direct key checks prevent:
- Rebinding
- Combos
- Animation‑driven actions
- Config‑based controls

A unified input layer is required.

### TASK: Collision Logic Scattered
Player, enemy, and tilemap each implement their own collision rules.  
A single CollisionSystem must replace these.

### TASK: Missing SpriteData / Asset Pipeline
Without SpriteData:
- No animation metadata
- No hitboxes
- No frame timing
- No directional animations
- No ability to add sprites without code changes

This blocks SCRUM‑42 entirely.

---

## 3. Recommended Sprint 2 Adjustments  
**Architecture‑First Sprint (Priority‑Weighted)**  
**Max Added Hours: 52.5**  
**Existing Sprint‑2 tasks kept only if they score high enough**

---

## 3.1 Tasks Removed from Sprint 2  
These tasks are feature/UI/gameplay or low‑priority relative to architecture.

| Jira ID | Task | Hours |
|--------|-------|--------|
| SCRUM‑42 | Player Combo Feedback / Animation | 2.5 |
| SCRUM‑24 | Attack Combo System | 3 |
| SCRUM‑22 | Combat Feedback (Knockback & Sound) | 3.75 |
| SCRUM‑30 | Chunk Stitching Logic | 2 |
| SCRUM‑31 | Playability Validation Pass | 2 |
| SCRUM‑35 | Chunk Registry System | 2.5 |
| SCRUM‑36 | Difficulty Scaling Parameters | 2 |
| SCRUM‑37 | Debug Output for Generation Steps | 2 |
| SCRUM‑38 | Refactor Tile Placement (Data Driven) | 2 |
| SCRUM‑40 | Tile Data Structure | 3 |
| SCRUM‑44 | Integrate TileMap with Level Data | 3 |
| SCRUM‑46 | Parallax Background Layers | 3 |
| SCRUM‑47 | Visible Tile Culling | 3 |
| SCRUM‑49 | Camera Class & Data Model | 3 |
| SCRUM‑101 | Main Menu | 3 |
| SCRUM‑103 | Pause Menu | 2 |

**Total Hours Removed = 43.75**  
**Max Hours Allowed to Add = 52.5**

---

## 3.2 Tasks Kept in Sprint 2 (High Priority Architecture or Bugfixes)

| Jira ID | Task | Hours |
|--------|-------|--------|
| SCRUM‑158 | Sprint 2 Architecture Re‑Evaluation | 0 |
| SCRUM‑138 | Fix Player Attack Not Triggering | 2 |
| SCRUM‑86 | Update Test Files | 1.5 |

**Total Kept = 3.5h**

---

## 3.3 New Sprint 2 Scope (Highest‑Priority Architecture Tasks)

Below are the **highest‑scoring tasks** across all architecture stories, added until the sprint reaches the **52.5h** limit.

---

### **SCRUM‑150 — Input System Refactor (Critical Architecture)**

| Task ID | Task | Hours |
|---------|-------|--------|
| SCRUM‑154 | Update Player + FSM to Use New Functions | 2 |
| SCRUM‑152 | Add Config Loading to InputHandler | 2 |
| SCRUM‑153 | Add Simple Action Functions | 1 |
| SCRUM‑151 | Create the Input Config File | 0.5 |
| SCRUM‑155 | Update Debug Overlay | 0.5 |
| SCRUM‑156 | Write a Simple Documentation Page | 0.5 |
| SCRUM‑157 | Test the Game | 1 |

**Subtotal = 7.5h**

---

### **SCRUM‑140 — Enemy FSM + AI Refactor (Critical Architecture)**

| Task ID | Task | Hours |
|---------|-------|--------|
| SCRUM‑147 | Integrate FSM + AIController into Enemy.cpp | 2 |
| SCRUM‑146 | Implement EnemyAIController | 2 |
| SCRUM‑145 | Create EnemyCombatComponent | 2 |
| SCRUM‑144 | Implement EnemyAttackState | 2 |
| SCRUM‑143 | Implement EnemyChaseState | 1 |
| SCRUM‑142 | Implement EnemyIdleState | 1 |
| SCRUM‑141 | Extract Enemy State Machine Interface | 0.5 |
| SCRUM‑148 | Remove Legacy Logic From Enemy.cpp | 1 |
| SCRUM‑149 | Regression Test Enemy Behavior | 1 |

**Subtotal = 12.5h**

---

### **SCRUM‑137 — Gameplay Bugfixes (Critical, Small, High‑Value)**

| Task ID | Task | Hours |
|---------|-------|--------|
| SCRUM‑139 | Fix Knockback Vertical Movement | 2 |
| SCRUM‑138 | Fix Player Attack Not Triggering (kept) | 2 |

**Subtotal = 4h (2h new + 2h kept)**

---

### **SCRUM‑122 — ItemFactory Architecture (Critical Architecture)**

| Task ID | Task | Hours |
|---------|-------|--------|
| SCRUM‑123 | Create ItemFactory class | 2.5 |
| SCRUM‑124 | Add static registration mechanism | 2 |
| SCRUM‑125 | Update item subclasses for factory creation | 3 |
| SCRUM‑126 | Update LootTable to use ItemFactory | 1 |
| SCRUM‑127 | Add weighted loot table support | 2 |
| SCRUM‑128 | Documentation + integration validation | 1.5 |

**Subtotal = 12h**

---

### **SCRUM‑112 — DebugOverlay Rendering (Secondary Architecture)**

| Task ID | Task | Hours |
|---------|-------|--------|
| SCRUM‑116 | Render DebugOverlay Sections Using SDL_ttf | 4 |
| SCRUM‑115 | Implement Text Rendering Helper | 3 |
| SCRUM‑114 | Integrate SDL_ttf and Load Font | 3 |

**Subtotal = 10h**

---

### **SCRUM‑104 — DebugConfig Integration (Secondary Architecture)**

| Task ID | Task | Hours |
|---------|-------|--------|
| SCRUM‑108 | Replace Existing Debug Macros | 1 |
| SCRUM‑111 | Update DEBUG_README.md | 0.5 |
| SCRUM‑110 | Add /debug list command | 0.5 |
| SCRUM‑109 | Add /debug reload command | 0.5 |
| SCRUM‑107 | Integrate DebugConfig into Initialization | 0.5 |

**Subtotal = 3h**

---

## 3.4 Total Hours Added



\[
7.5 + 12.5 + 4 + 12 + 10 + 3 = 49 \text{ hours}
\]



**49h ≤ 52.5h allowed**  
**Workload rule satisfied**

---

## 3.5 Final Sprint 2 Scope (After Adjustment)

### **KEPT (3.5h)**  
- SCRUM‑158 — Architecture Re‑Evaluation  
- SCRUM‑138 — Fix Player Attack  
- SCRUM‑86 — Update Test Files  

### **ADDED (49h)**  
- All tasks under SCRUM‑150  
- All tasks under SCRUM‑140  
- All tasks under SCRUM‑137  
- All tasks under SCRUM‑122  
- All tasks under SCRUM‑112  
- All tasks under SCRUM‑104  

### **REMOVED (43.75h)**  
- All feature/UI/gameplay tasks listed in Section 3.1

---

## End of Document
