#  MONSTER_SPRITES_TEMPLATE.md  
### Authoritative Format for All Monster Sprite Metadata Files  
### (SpriteSheetCache + AnimationSelectionSystem Compatible)

---

#  Overview

This document defines the **universal JSON schema** for all monster sprite metadata in the engine.

Every monster — Goblin, Skeleton, Slime, Rat, Ogre, Lich, etc. — must follow this exact structure.

This ensures:

- Deterministic animation naming  
- Zero architectural drift  
- Compatibility with:
  - **SystemLoader**
  - **SpriteDataLoader**
  - **SpriteSheetCache**
  - **AnimationSelectionSystem**
  - **AnimationSystem**
- Clean separation between:
  - *Sprite metadata* (this file)
  - *Entity configuration* (separate JSON)

Sprite metadata files contain **only animation definitions**.  
No transforms, no pivots, no offsets, no gameplay data.

---

#  Sprite Metadata Location

All monster sprite metadata files live under:

```
Assets/SpriteData/Monsters/<MonsterName>/<MonsterName>_Sprites.json
```

Examples:

```
Assets/SpriteData/Monsters/Goblin/Goblin_Sprites.json
Assets/SpriteData/Monsters/Skeleton/Skeleton_Sprites.json
Assets/SpriteData/Monsters/Slime/Slime_Sprites.json
```

---

#  How Sprite Metadata Is Loaded

1. **SystemLoader** reads:

```
Assets/Data/SpriteDataIndex.json
```

Example:

```jsonc
{
  "spriteFiles": [
    "Assets/SpriteData/Monsters/Goblin/Goblin_Sprites.json",
    "Assets/SpriteData/Monsters/Skeleton/Skeleton_Sprites.json"
  ]
}
```

2. **SystemLoader** loads each JSON file  
3. **SpriteDataLoader** converts JSON → SpriteSheet objects  
4. **SpriteSheetCache** registers all sheets globally  
5. **EntityLoader** maps animation names → sheet names  
6. **AnimationSelectionSystem** chooses which animation to play  
7. **AnimationSystem** plays the animation  

---

#  Rules for All Monster Sprite Metadata

##  1. Sprite metadata JSON contains **ONLY animation definitions**
No:

- pivot  
- scale  
- feet offset  
- hitboxes  
- hurtboxes  
- gameplay data  

Those belong in the **entity JSON**, not here.

---

##  2. All animations must follow deterministic naming

### Required (every monster must implement these):

```
idle_east
idle_west
walk_east
walk_west
run_east
run_west
attack_east_01
attack_west_01
death_east
death_west
dead_east
dead_west
```

### Optional but recommended:

```
jump_up_east
jump_up_west
fall_east
fall_west
running_jump_east
running_jump_west
turn_east_to_west_01
turn_west_to_east_01
```

---

##  3. All animations must specify:

| Field          | Description |
|----------------|-------------|
| `texture`      | Path to PNG sheet |
| `spriteWidth`  | Width of each frame |
| `spriteHeight` | Height of each frame |
| `frames`       | Array of frame indices |
| `speed`        | Seconds per frame |
| `loop`         | Whether animation loops |

---

#  Universal Monster Sprite Metadata Template

Use this as the base for **all** monster sprite JSON files.

```jsonc
{
  "animations": {
    "idle_east": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/idle_east.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0],
      "speed": 0.0,
      "loop": false
    },
    "idle_west": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/idle_west.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0],
      "speed": 0.0,
      "loop": false
    },

    "walk_east": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/walk_east_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5],
      "speed": 0.10,
      "loop": true
    },
    "walk_west": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/walk_west_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5],
      "speed": 0.10,
      "loop": true
    },

    "run_east": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/run_east_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5],
      "speed": 0.08,
      "loop": true
    },
    "run_west": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/run_west_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5],
      "speed": 0.08,
      "loop": true
    },

    "jump_up_east": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/jump_up_east_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7,8],
      "speed": 0.10,
      "loop": false
    },
    "jump_up_west": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/jump_up_west_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7,8],
      "speed": 0.10,
      "loop": false
    },

    "fall_east": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/fall_east_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7,8,9,10],
      "speed": 0.10,
      "loop": true
    },
    "fall_west": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/fall_west_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7,8,9,10],
      "speed": 0.10,
      "loop": true
    },

    "attack_east_01": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/attack_east_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7],
      "speed": 0.07,
      "loop": false
    },
    "attack_west_01": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/attack_west_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7],
      "speed": 0.07,
      "loop": false
    },

    "turn_east_to_west_01": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/turn_east_to_west_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4],
      "speed": 0.05,
      "loop": false
    },
    "turn_west_to_east_01": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/turn_west_to_east_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4],
      "speed": 0.05,
      "loop": false
    },

    "death_east": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/death_east_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7,8,9,10,11,12],
      "speed": 0.12,
      "loop": false
    },
    "death_west": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/death_west_01_sheet.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0,1,2,3,4,5,6,7,8,9,10,11,12],
      "speed": 0.12,
      "loop": false
    },

    "dead_east": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/dead_east.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0],
      "speed": 0.0,
      "loop": false
    },
    "dead_west": {
      "texture": "Assets/SpriteData/Monsters/<MonsterName>/dead_west.png",
      "spriteWidth": 88,
      "spriteHeight": 88,
      "frames": [0],
      "speed": 0.0,
      "loop": false
    }
  }
}
```

---

#  Versioning Notes

This template replaces all older sprite metadata formats.

Key differences:

- No more per‑animation pivot/offset fields  
- No more per‑monster custom naming  
- No more embedded gameplay data  
- Strict naming conventions enforced  
- Fully compatible with SpriteSheetCache  
- Fully compatible with AnimationSelectionSystem  

---

#  This is now the authoritative template for all monster sprite metadata.

If you want, I can also generate:

- **ENTITY_SPRITE_README.md**  
- **SPRITE_DATA_INDEX_README.md**  
- **ANIMATION_SYSTEM_README.md**  

Just tell me which one you want next.