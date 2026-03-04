#pragma once
#include <string>
#include "CollisionType.h"

/*
    TileDefinition
    __________________________________________________________________________________
    This struct defines the minimal metadata required for a tile in the game.

    SCRUM‑92 requires a unified metadata schema shared between:
      - the runtime (tilemap/chunk builder)
      - the Tilemap Editor (UI panels, palette, viewport)

    Fields:
      id           : Unique identifier for the tile.
      name         : Human-readable label used in editor UI.
      spriteIndex  : Index into the tileset atlas (runtime + editor use this).
      collision    : CollisionType enum describing how the tile behaves.
      isAnimated   : Whether the tile uses an animation sequence.

    This struct is intentionally minimal. Additional fields (e.g., metadata,
    tags, editor-only properties) can be added in future stories.
*/
struct TileDefinition {
    int id;
    std::string name;
    int spriteIndex;
    CollisionType collision;
    bool isAnimated;
};