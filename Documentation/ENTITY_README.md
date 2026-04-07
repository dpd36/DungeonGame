#  ENTITY_README.md  
### Authoritative Specification for `entity.json` Files  
### (ECS-Compatible, Animation-Ready, Future-Proof)

---

#  Overview

`entity.json` defines **gameplay‑level metadata** for any entity in the engine:

- Monsters  
- NPCs  
- Items  
- Projectiles  
- Summons  
- Bosses  
- Environmental hazards  

This file **does not** contain sprite metadata — that lives in the monster’s SpriteData JSON.  
Instead, `entity.json` defines:

- Entity identity (PMMMXX ID)  
- Stats  
- Movement parameters  
- Collision bounds  
- Animation mapping  
- Behavior configuration  
- Drops  
- Spawn rules  
- Future AI extensions  

This file is consumed by:

- **SystemLoader**  
- **EntityLoader**  
- **ECS (Transform, Physics, Combat, AI)**  
- **AnimationSelectionSystem**  
- **SpriteSheetCache**  

---

#  File Location

All entity definitions live under:

```
Assets/Data/Entities/<EntityName>/entity.json
```

Examples:

```
Assets/Data/Entities/Goblin/entity.json
Assets/Data/Entities/Skeleton/entity.json
Assets/Data/Entities/Slime/entity.json
```

---

#  PMMMXX — Universal Entity ID Format

Every entity must define a **6‑digit ID**:

```
P   = Category (1 = monster, 2 = item, 3 = projectile, etc.)
MMM = Family (000–999)
XX  = Level (00–99)
```

Example:

```
100201 → Monster, family 002, level 01
```

This ID is used by:

- Spawn system  
- Loot tables  
- AI  
- Save/load  
- Debugging  
- Animation selection  

---

#  Authoritative `entity.json` Schema

```jsonc
{
  "id": 100201,                     // PMMMXX entity ID
  "name": "Goblin",                 // Display name
  "category": "monster",            // monster | npc | item | projectile | hazard

  "spriteSheet": "Goblin",          // Name registered in SpriteSheetCache
  "defaultAnimation": "idle_east",  // Animation played on spawn

  "stats": {
    "maxHealth": 20,
    "attack": 4,
    "defense": 1,
    "speed": 2.0,
    "aggroRange": 160,
    "attackRange": 32
  },

  "physics": {
    "width": 20,
    "height": 28,
    "offsetX": 4,
    "offsetY": 4,
    "gravity": true,
    "collides": true
  },

  "movement": {
    "walkSpeed": 1.2,
    "runSpeed": 2.4,
    "jumpStrength": 6.0
  },

  "behavior": {
    "type": "basic_melee",          // AI behavior module
    "wander": true,
    "chase": true,
    "attackCooldown": 0.8
  },

  "drops": {
    "goldMin": 1,
    "goldMax": 4,
    "lootTable": "goblin_loot"
  },

  "spawn": {
    "biomes": ["dungeon"],
    "minLevel": 1,
    "maxLevel": 3
  }
}
```

---

#  Field Breakdown

##  Identity

| Field | Description |
|-------|-------------|
| `id` | PMMMXX universal entity ID |
| `name` | Display name |
| `category` | monster, npc, item, projectile, hazard |

---

##  Sprite & Animation

| Field | Description |
|-------|-------------|
| `spriteSheet` | Name registered in SpriteSheetCache |
| `defaultAnimation` | Animation played on spawn |

Animations themselves live in:

```
Assets/SpriteData/Monsters/<Name>/<Name>_Sprites.json
```

---

##  Stats

| Field | Description |
|-------|-------------|
| `maxHealth` | Hit points |
| `attack` | Damage |
| `defense` | Damage reduction |
| `speed` | Base movement speed |
| `aggroRange` | Distance to detect player |
| `attackRange` | Distance to attack |

---

##  Physics

| Field | Description |
|-------|-------------|
| `width` / `height` | Collision box size |
| `offsetX` / `offsetY` | Offset inside sprite |
| `gravity` | Whether gravity applies |
| `collides` | Whether entity collides with world |

---

##  Movement

| Field | Description |
|-------|-------------|
| `walkSpeed` | Horizontal speed |
| `runSpeed` | Faster movement |
| `jumpStrength` | Vertical impulse |

---

##  Behavior

| Field | Description |
|-------|-------------|
| `type` | AI module name (FSM or behavior tree) |
| `wander` | Random idle movement |
| `chase` | Pursue player |
| `attackCooldown` | Seconds between attacks |

Future expansions (see below) will extend this.

---

##  Drops

| Field | Description |
|-------|-------------|
| `goldMin` / `goldMax` | Gold drop range |
| `lootTable` | Name of loot table |

Loot tables live in:

```
Assets/Data/LootTables/<table>.json
```

---

##  Spawn Rules

| Field | Description |
|-------|-------------|
| `biomes` | Allowed biome names |
| `minLevel` / `maxLevel` | Level scaling range |

---

#  Future Expansion Points

The entity system is designed to scale.  
Here are the planned/possible future extensions:

---

## 1. **Elemental Affinities**

```json
"elements": {
  "fireResist": 0.2,
  "iceResist": -0.1,
  "poisonResist": 0.5
}
```

---

## 2. **Advanced AI Modules**

```json
"behavior": {
  "type": "behavior_tree",
  "tree": "goblin_bt.json"
}
```

---

## 3. **Hitboxes / Hurtboxes**

```json
"hitboxes": [
  { "x": 4, "y": 6, "w": 12, "h": 10 }
]
```

---

## 4. **Equipment**

```json
"equipment": {
  "weapon": 200101,
  "armor": 300201
}
```

---

## 5. **Animation Overrides**

```json
"animationOverrides": {
  "attack_east": "attack_east_02"
}
```

---

## 6. **Sound Hooks**

```json
"sounds": {
  "attack": "goblin_attack.wav",
  "death": "goblin_die.wav"
}
```

---

## 7. **Faction System**

```json
"faction": "goblins"
```

---

## 8. **Status Effect Immunities**

```json
"immunities": ["poison", "stun"]
```

---

#  Summary

`entity.json` defines **gameplay identity**, not sprite data.  
It is the authoritative source for:

- Stats  
- Physics  
- Movement  
- Behavior  
- Drops  
- Spawn rules  
- Animation mapping  

It is designed to be:

- Deterministic  
- Extensible  
- ECS‑friendly  
- Animation‑system‑compatible  
- Future‑proof  

This README is the **canonical reference** for all entity definitions in the engine.

---
