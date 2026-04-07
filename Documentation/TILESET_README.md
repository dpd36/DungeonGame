#  TILESET_README.md
### Authoritative Specification for the Tileset System (Numbered Tileset Schema)

---

##  Overview

The **Tileset system** defines how a PNG tilesheet is sliced into individual tiles for use by the rendering pipeline.  
Tilesets provide **metadata only** — no textures, no SDL types, and no rendering logic.

Tileset metadata is consumed by:

- **TilesetCache** (stores metadata + textures by ID)
- **TileRenderer** (slices tilesheet into source rects)
- **TilemapCollision** (reads per‑tile metadata)
- **GameLoader** (constructs collision oracle)

Tilesets are referenced by **numeric IDs**, not file paths.  
These IDs are defined in:

```
Assets/Data/TilesetFileRegistry.json
```

---

##  Tileset Responsibilities

A Tileset describes:

- The PNG filename (relative path)
- The width and height of each tile (in pixels)
- The number of columns in the tilesheet
- Optional overrides for tile size and layout
- Per‑tile metadata (solid, hazard, friction, spawn pool, etc.)

Tilesets do **not**:

- Load PNG textures  
- Perform rendering  
- Interpret tilemaps  
- Store world or chunk data  

---

##  File Locations

```
Assets/Data/TilesetFileRegistry.json   ← authoritative tileset list
Assets/Data/TileMetadata.json          ← universal per‑tile metadata
Assets/Textures/*.png                  ← tilesheet images
```

---

#  TilesetFileRegistry.json (Authoritative Format)

This registry defines **all tilesets** available to the engine.

```jsonc
{
  "tilesets": [
    {
      "id": 1,                     // Unique numeric ID
      "file": "dungeon_tiles.png", // PNG filename
      "tileWidth": 16,             // Optional override
      "tileHeight": 16,
      "columns": 16                // Required
    }
  ]
}
```

### Field Definitions

| Field        | Type    | Description |
|--------------|---------|-------------|
| `id`         | int     | Unique numeric ID referenced by chunks |
| `file`       | string  | PNG filename (relative to texture root) |
| `tileWidth`  | int     | Optional override for tile width |
| `tileHeight` | int     | Optional override for tile height |
| `columns`    | int     | Required; number of tiles per row |

---

#  TileMetadata.json (Universal Metadata)

This file defines **per‑tile properties** shared across all tilesets unless overridden.

```jsonc
{
  "tileWidth": 16,
  "tileHeight": 16,
  "columns": 16,

  "tiles": [
    {
      "id": 0,
      "solid": false,
      "hazard": false,
      "slope": false,
      "friction": 1.0,
      "randomSpawnPool": ""
    }
  ]
}
```

### Per‑Tile Fields

| Field             | Type    | Description |
|------------------|---------|-------------|
| `id`             | int     | Tile index |
| `solid`          | bool    | Blocks movement |
| `hazard`         | bool    | Damages entities |
| `slope`          | bool    | Marks tile as slope |
| `friction`       | float   | Movement friction multiplier |
| `randomSpawnPool`| string  | Biome spawn pool tag |

---

#  Tileset Class (C++)

The `Tileset` class is a **pure metadata container**.

### Contains:

- `int tileWidth`
- `int tileHeight`
- `int columns`
- `std::vector<TileMetadata> metadata`
- `bool IsValid() const`

### Does NOT contain:

- SDL_Texture*
- File paths
- Rendering logic

Textures are stored separately in **TilesetCache**.

---

#  TilesetCache (ID‑Based Registry)

TilesetCache stores:

- `unordered_map<int, SDL_Texture*>`
- `unordered_map<int, Tileset>`

Textures and metadata are registered by SystemLoader:

```
LoadTilesetRegistry → TilesetCache::Register(id, texture, metadata)
```

TileRenderer retrieves them via:

```
TilesetCache::Get().GetTexture(id)
TilesetCache::Get().GetMetadata(id)
```

---

#  Rendering Pipeline Integration

```
TilesetFileRegistry.json → SystemLoader → TilesetCache
TileMetadata.json        → SystemLoader → TilesetCache
ChunkTemplate            → GameLoader   → Tilemap (tilesetId)
TileRenderer             → TilesetCache → SDL_RenderCopy
```

### Responsibilities Breakdown

| Component        | Responsibility |
|------------------|----------------|
| Tileset          | Metadata only |
| TilesetCache     | Stores textures + metadata by ID |
| TextureManager   | Loads PNG into SDL_Texture |
| Tilemap          | Stores tile IDs + tilesetId |
| TileRenderer     | Draws tiles using Tileset + Tilemap |
| TilemapCollision | Reads per‑tile metadata |

---

#  Validation Rules

A tileset is valid if:

- `id` is unique  
- `file` exists  
- `columns > 0`  
- `tileWidth > 0`  
- `tileHeight > 0`  
- Metadata array is non‑empty  

SystemLoader logs detailed errors for invalid entries.

---

#  Versioning Notes

This document replaces the old path‑based Tileset README.

Old field:

```json
"texture": "path/to/file.png"
```

New system:

```json
"tilesetId": 1
```

Tilesets are now **ID‑based**, **registry‑driven**, and **fully decoupled** from chunk files.

---
