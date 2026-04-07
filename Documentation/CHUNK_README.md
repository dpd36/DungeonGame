#  CHUNK_README.md
### Authoritative Specification for Chunk JSON Format (Numbered Tileset Schema)

---

##  Overview

A **Chunk JSON file** defines a reusable piece of authored level geometry.  
Chunks are consumed by **SystemLoader**, stored as `ChunkTemplate`, and used by:

- Procedural generation  
- Static map loading  
- WorldGrid assembly  
- Tilemap construction  
- Spawn systems (PMMMXX)  

Chunks contain **no textures**, **no file paths**, and **no rendering data**.  
All tileset selection is done via a **numeric tilesetId** that maps into:

```
Assets/Data/TilesetFileRegistry.json
```

---

##  Chunk JSON Schema (Authoritative)

```jsonc
{
  "id": "string",            // Unique chunk identifier
  "width": 16,               // Width in tiles
  "height": 12,              // Height in tiles

  "tilesetId": 1,            // Numeric ID → TilesetFileRegistry.json

  "biome": "dungeon",        // Biome name (used for spawn pools)
  "difficulty": 1,           // Optional difficulty rating

  "tags": ["connector"],     // Optional filtering tags

  "entranceLeft": false,     // Connectivity flags
  "entranceRight": true,
  "entranceTop": false,
  "entranceBottom": true,

  "layers": [
    {
      "name": "ground",      // Layer name
      "tiles": [             // 2D array of tile IDs
        [0, 0, 1, 1, 1, 0],
        [0, 2, 3, 3, 2, 0]
      ]
    }
  ],

  "directSpawns": [
    {
      "entityId": 100201,    // PMMMXX format
      "x": 3,                // Tile coordinate
      "y": 5
    }
  ]
}
```

---

##  Tileset Selection (tilesetId)

Chunks no longer reference PNG filenames.

Instead, they reference a **numeric tilesetId**, which maps into:

### `TilesetFileRegistry.json`

```jsonc
{
  "tilesets": [
    {
      "id": 1,
      "file": "dungeon_tiles.png",
      "tileWidth": 16,
      "tileHeight": 16,
      "columns": 16
    }
  ]
}
```

This ensures:

- Deterministic tileset selection  
- No path drift  
- No per‑chunk texture loading  
- Clean separation between authored data and engine resources  

---

##  Layer Rules

Each layer must:

- Have a unique `name`
- Contain exactly `height` rows
- Each row must contain exactly `width` integers
- Tile IDs must be valid indices into the tileset’s metadata

Example:

```json
"layers": [
  {
    "name": "ground",
    "tiles": [
      [0, 1, 1, 0],
      [2, 3, 3, 2]
    ]
  }
]
```

---

##  Spawn System (PMMMXX Format)

Chunks may define **explicit spawns**:

```json
"directSpawns": [
  { "entityId": 100201, "x": 3, "y": 5 }
]
```

Where:

```
P   = Category (1 = monster, 2 = item, etc.)
MMM = Family (000–999)
XX  = Level (00–99)
```

Biome‑based random spawns are resolved at runtime using:

```
BiomeSpawnRules.json
```

---

##  Entrances & Connectivity

Chunks may define directional entrances:

```json
"entranceLeft": true
"entranceRight": false
"entranceTop": false
"entranceBottom": true
```

These are used by:

- Procedural generation  
- Room stitching  
- Pathfinding constraints  

---

##  Validation Rules

SystemLoader will reject chunks that violate:

- Missing `id`
- Missing `tilesetId`
- Invalid dimensions
- Layer size mismatches
- Out‑of‑bounds direct spawns

---

##  Minimal Valid Chunk Example

```json
{
  "id": "room_01",
  "width": 4,
  "height": 2,
  "tilesetId": 1,
  "biome": "dungeon",
  "difficulty": 1,

  "layers": [
    {
      "name": "ground",
      "tiles": [
        [0, 1, 1, 0],
        [2, 3, 3, 2]
      ]
    }
  ]
}
```

---

##  File Location

All chunk JSON files should live under:

```
Assets/Chunks/
```

SystemLoader will recursively load all `.json` files in this directory.

---

##  Versioning Notes

This schema replaces the old:

```json
"tileset": "filename.png"
```

All chunk files must be migrated to:

```json
"tilesetId": <number>
```

---
