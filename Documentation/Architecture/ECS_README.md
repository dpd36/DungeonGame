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

## 3. Component Storage Layer (SCRUM‑161)

The Component Storage layer is responsible for holding all component data in a
cache‑friendly, type‑segregated format. Each component type (e.g., Position,
Velocity, Health) has its own `ComponentStorage<T>` instance.

### 3.1 ComponentStorage<T>

`ComponentStorage<T>` is a templated, header‑only class that stores components
using a **sparse/dense array layout**:

- **Dense array (`m_components`)**  
  Stores all component values contiguously for fast iteration.

- **Owners array (`m_owners`)**  
  Parallel to the dense array; stores the `Entity::ID` for each component.

- **Sparse array (`m_sparse`)**  
  Maps `Entity::ID → dense index` or `-1` if the entity does not have this component.

This design provides:

- **O(1)** Add, Remove, Has, and Get operations  
- **Cache‑friendly iteration** for systems  
- **No inheritance, no virtual calls, no gameplay logic**  
- **Strict separation of data from behavior**

Each component type has exactly one storage instance, created on demand.

### 3.2 ComponentManager

`ComponentManager` owns and manages all `ComponentStorage<T>` instances. It
provides:

- **Type‑safe access** via `GetStorage<T>()`
- **Lazy creation** of storages when first requested
- **Centralized cleanup** of components belonging to destroyed entities
- **Type‑erased internal storage** (no macros or registration boilerplate)

The manager does *not* implement gameplay logic. It only coordinates storage and
lifecycle.

### 3.3 Cleanup Strategy (Option B)

The ECS uses a centralized cleanup model:

- `EntityRegistry` is the **single source of truth** for entity liveness.
- `ComponentManager` periodically calls `CleanupDestroyedEntities()`.
- Each storage removes components for entities that are no longer alive.

This keeps `ComponentStorage<T>` simple and predictable while ensuring that
component data never outlives its entity.

### 3.4 Summary

The Component Storage layer provides the foundation for all ECS systems:

```
[ EntityRegistry ]  →  owns entity lifecycle
[ ComponentManager ] → owns all component storages
[ ComponentStorage<T> ] → stores data for each component type

```

This architecture ensures:

- Fast iteration  
- Predictable memory layout  
- Clean separation of concerns  
- Scalable, data‑driven entity behavior  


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

## SystemManager

The **SystemManager** is responsible for orchestrating all ECS `System` instances. It does not own entities or components; instead, it coordinates the execution of systems that operate on them. Systems are lightweight logic units (e.g., MovementSystem, CollisionSystem, CombatSystem) that read/write components through the `ComponentManager` and query entity state through the `EntityRegistry`.

### Responsibilities
- Own and manage all registered `System` instances  
- Execute systems in a deterministic order each frame  
- Allow systems to be enabled or disabled at runtime  
- Support basic ordering via integer order keys  
- Provide type‑safe system registration  
- Maintain stable ordering for systems with equal order keys  

The SystemManager does **not**:
- Store components (see `ComponentManager`)  
- Own entities (see `EntityRegistry`)  
- Contain gameplay logic  
- Know which components a system uses  

### System Ordering
Each system is assigned an integer **order key** when registered:

- Lower order values run earlier  
- Systems with equal order preserve insertion order (stable sort)  
- Order can be changed at runtime via `SetOrder<T>(newOrder)`  

This provides a simple, scalable way to express dependencies:
```
InputSystem       (0)
MovementSystem    (10)
CollisionSystem   (20)
CombatSystem      (30)
AnimationSystem   (40)
```

This avoids subtle bugs such as collision running before movement or animation running before state updates.

### Enable / Disable Systems
Systems can be toggled at runtime:

- Useful for debugging  
- Useful for pausing subsystems  
- Useful for disabling expensive systems in menus or cutscenes  

Disabled systems remain registered but are skipped during `UpdateAll()`.

### Execution Model
Each frame, the SystemManager:

1. Sorts systems by order key (if dirty)  
2. Iterates through all systems  
3. Skips disabled systems  
4. Calls `Update(registry, components, dt)` on each enabled system  

This ensures deterministic, predictable system execution.

### Example Usage
```cpp
systemManager.AddSystem<InputSystem>(0);
systemManager.AddSystem<MovementSystem>(10);
systemManager.AddSystem<CollisionSystem>(20);

// Disable combat during cutscenes
systemManager.Disable<CombatSystem>();

// Change ordering at runtime
systemManager.SetOrder<AnimationSystem>(50);
```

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
