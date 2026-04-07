# REGISTRY_SYSTEM_README.md
### Authoritative Specification for Entity Registries (PMMMXX Family-Based System)

---

#  Overview

The DungeonGame engine uses a **family‑based registry system** to declare which entity families exist for each PMMMXX category.

Each registry file corresponds to a **single P‑category**:

| P | Category     | Registry File             |
|---|--------------|---------------------------|
| 1 | Monsters     | MonsterRegistry.json      |
| 2 | Items        | ItemRegistry.json         |
| 3 | Projectiles  | ProjectileRegistry.json   |
| 4 | NPCs         | NPCRegistry.json          |
| 5 | Player       | PlayerRegistry.json       |

Registries contain **only MMM family identifiers**, not full PMMMXX IDs.

The engine reconstructs full IDs internally.

---

#  PMMMXX Format (Recap)

```
P   = Category (1 = monster, 5 = player, etc.)
MMM = Family identifier (000–999)
XX  = Level (00–99)
```

### Registry rules:

- **P is implied by the registry file**
- **MMM is stored in the registry**
- **XX is determined dynamically (monsters) or fixed (players)**

---

#  Registry File Locations

All registry files live under:

```
Assets/Data/Registries/
```

Example:

```
Assets/Data/Registries/MonsterRegistry.json
Assets/Data/Registries/PlayerRegistry.json
```

---

#  MonsterRegistry.json (P = 1)

Stores **only monster family identifiers (MMM)**.

```json
{
  "monsters": [
    { "idName": "Goblin",   "id": 3 },
    { "idName": "Skeleton", "id": 5 }
  ]
}
```

### Engine interpretation:

- P = 1 (monster)
- MMM = 003, 005
- XX = determined by spawn system

Full IDs reconstructed at runtime:

```
100300
100500
```

---

#  PlayerRegistry.json (P = 5)

Stores **only the player family identifier (MMM)**.

```json
{
  "player": {
    "idName": "Barbarian",
    "id": 1
  }
}
```

### Engine interpretation:

- P = 5 (player)
- MMM = 001
- XX = 00 (players always use 00)

Full ID reconstructed:

```
500100
```

---

#  Why Registries Store Only MMM

###  Identity is the family number  
MMM is the stable, canonical identifier.

###  P is implied  
The registry file itself defines the category.

###  XX is dynamic  
- Monsters: level scaling  
- Players: always 00  
- Items/projectiles: usually 00  

###  Paths are not identity  
EntityLoader resolves MMM → entity.json using folder conventions.

###  Registries declare *existence*, not implementation  
They tell the engine **which families exist**, not where they live.

---

#  How SystemLoader Uses Registries

1. Load each registry file  
2. Extract MMM values  
3. Reconstruct full PMMMXX IDs  
4. Locate entity.json using deterministic folder structure  
5. Load entity.json via EntityLoader  
6. Build an internal map:

```
fullId → EntityDefinition
```

This map is **not stored on disk** — it is built at runtime.

---

#  Folder Structure Convention

Entity definitions must follow:

```
Assets/Data/Entities/<Name>/entity.json
```

Example:

```
Assets/Data/Entities/Goblin/entity.json
Assets/Data/Entities/Barbarian/entity.json
```

EntityLoader validates:

- MMM matches entity.json’s internal family number  
- Folder name matches entity.json’s internal name  

---

#  Summary

- Each P‑category has its own registry  
- Registries store only MMM  
- SystemLoader reconstructs full PMMMXX  
- EntityLoader resolves MMM → entity.json  
- No master registry file exists on disk  
- The engine builds a unified internal map at runtime  

This system is deterministic, scalable, and prevents architectural drift.

---
