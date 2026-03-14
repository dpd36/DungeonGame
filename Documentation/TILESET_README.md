# Tileset System Overview

The Tileset system defines how a PNG tilesheet is sliced into individual tiles
for use by the rendering pipeline. It provides metadata only — no textures, no
SDL types, and no rendering logic. The Tileset is consumed by the TextureManager
and TileRenderer during the rendering phase.

---

## Purpose of a Tileset

A Tileset describes:

- The path to the PNG tilesheet
- The width and height of each tile (in pixels)
- The number of columns and rows in the tilesheet grid

This metadata allows the renderer to compute the correct source rectangles when
drawing tiles to the screen.

---

## JSON Format

Tilesets are defined using a simple JSON file.

### Example

    {
        "texture": "src/Assets/Textures/basic_tileset.png",
        "tileWidth": 16,
        "tileHeight": 16,
        "columns": 8,
        "rows": 8
    }

### Field Descriptions

| Field        | Type    | Description                                      |
|--------------|---------|--------------------------------------------------|
| `texture`    | string  | Path to the PNG tilesheet                        |
| `tileWidth`  | integer | Width of each tile in pixels                     |
| `tileHeight` | integer | Height of each tile in pixels                    |
| `columns`    | integer | Number of tiles horizontally in the PNG          |
| `rows`       | integer | Number of tiles vertically in the PNG            |

---

## Code Components

### `Tileset.h`

A pure data structure containing:

- `texturePath`
- `tileWidth`
- `tileHeight`
- `columns`
- `rows`
- `IsValid()` helper

### `TilesetLoader.h / .cpp`

Responsible for:

- Opening and parsing the JSON file
- Extracting metadata
- Validating fields
- Logging errors
- Returning a populated `Tileset` object

**Does NOT:**

- Load PNG textures  
- Render tiles  
- Interpret tilemaps  

---

## How Tileset Fits Into the Engine

The Tileset system is one part of the tile rendering pipeline:

    TilesetLoader → Tileset → TextureManager → TileRenderer
    TilemapLoader → Tilemap  → TileRenderer

### Responsibilities Breakdown

| Component        | Responsibility                                      |
|------------------|------------------------------------------------------|
| Tileset          | Metadata describing the tilesheet                    |
| TilesetLoader    | Loads metadata from JSON                             |
| TextureManager   | Loads the PNG into an SDL_Texture                    |
| Tilemap          | Stores tile IDs placed in the world                  |
| TilemapLoader    | Loads tilemap layout from JSON                       |
| TileRenderer     | Draws tiles using Tileset + Tilemap + TextureManager |

---

## Example Directory Layout

    src/
     ├── Assets/
     │    ├── Textures/
     │    │     basic_tileset.png
     │    └── Tiles/
     │          basic_tileset.json
     └── Engine/
          └── Resources/
                Tileset.h
                Tileset.cpp
                TilesetLoader.h
                TilesetLoader.cpp

---

## Validation

A Tileset is considered valid if:

- `texture` is non-empty  
- `tileWidth > 0`  
- `tileHeight > 0`  
- `columns > 0`  
- `rows > 0`  

The loader logs detailed errors if any fields are missing or invalid.

---

## Next Steps in the Rendering Pipeline

After SCRUM‑130 (Tileset Loading), the next tasks are:

1. **SCRUM‑131** — TextureManager loads the PNG  
2. **SCRUM‑132** — TileRenderer draws tiles using Tileset + Tilemap  
3. **SCRUM‑133** — Player rendering  
4. **SCRUM‑134** — Enemy rendering  

This README serves as the reference for SCRUM‑130 and all future tile-related work.

