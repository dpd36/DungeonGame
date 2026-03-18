# ECS Overview (Entity–Component–System)

The Universal Entity System replaces the old inheritance‑based gameplay architecture with a clean, scalable ECS model. ECS separates identity, data, and behavior into three parts:

- **Entity** — a lightweight ID (no logic, no data)
- **Component** — pure data attached to an entity
- **System** — logic that operates on entities with specific components

This structure eliminates deep class hierarchies, reduces duplication, and allows the engine to scale to many object types (players, monsters, items, scenery, etc.) without rewriting behavior.

---

## 1. Entity
Entities are defined in `Entity.h` and represent **unique IDs only**.

**Key properties:**
- Fast to create and destroy  
- Comparable and easy to store  
- ID `0` is reserved as invalid  
- All game objects (player, NPCs, monsters, items, scenery) are represented as entities  

Entities contain **no gameplay logic** and **no component data**.

---

## 2. Entity Registry
Implemented in SCRUM‑160, the `EntityRegistry` manages the lifecycle of all entities.

**Responsibilities:**
- Create new entities  
- Destroy entities safely  
- Track which IDs are alive  
- Provide a compact list of active entities for systems to iterate over  

The registry is the foundation of the ECS and must be initialized before any systems run.

---

## 3. Component Storage
Each component type (Transform, Physics, Animation, AI, etc.) is stored in a dedicated `ComponentStorage<T>`.

**Features:**
- O(1) Add / Remove / Get  
- Dense, cache‑friendly arrays  
- Sparse index table for fast lookup  
- One storage per component type  

Systems use these storages to read and write component data.

---

## 4. Systems
Systems contain the logic of the game.  
They operate on entities that have the required components.

Examples:
- **PhysicsSystem** → Transform + Physics  
- **AnimationSystem** → Animation + Sprite  
- **AISystem** → AI + Transform  
- **RenderSystem** → Sprite + Transform  

Systems never store data; they only process it.

---

## 5. Why ECS?
ECS solves the problems caused by inheritance‑based gameplay code:

- No deep class trees  
- No duplicated logic across enemy types  
- No special‑case behavior in Player.cpp  
- Easy to add new object types  
- Systems run efficiently over dense component arrays  
- Clean separation of identity, data, and behavior  

This architecture supports long‑term scalability and clean engine design.
