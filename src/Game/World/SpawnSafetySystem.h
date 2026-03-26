#pragma once

#include "Game/World/Tilemap.h"

/**
 * SpawnSafetySystem.h
 * --------------------
 * Provides utility functions that ensure entities never spawn inside or
 * below solid terrain. This acts as a "spawn safety net" that corrects
 * invalid spawn positions based on tilemap collision data.
 *
 * Responsibilities:
 *   - Determine ground height at a given world X coordinate.
 *   - Adjust entity spawn Y positions to ensure valid placement.
 *   - Prevent entities from spawning inside tiles, falling forever,
 *     or becoming stuck in collision geometry.
 *
 * Design Notes:
 *   - Stateless utility class (no instances required).
 *   - Uses Tilemap's public API exclusively:
 *         GetTileWidth(), GetTileHeight(),
 *         GetTile(), GetWidth(), GetHeight()
 *   - Solidity is determined by Tile::isSolid.
 *   - Supports rectangular tiles (tileWidth != tileHeight).
 */
class SpawnSafetySystem
{
public:

    /**
     * FindGroundY
     * -----------
     * Scans downward through the tilemap column at the given world X
     * coordinate and returns the world‑space Y position of the first
     * solid tile.
     *
     * Parameters:
     *   worldX : World‑space X coordinate to sample.
     *   map    : Tilemap containing collision metadata.
     *
     * Returns:
     *   World‑space Y coordinate of the top of the first solid tile.
     *   If no solid tile exists, returns the bottom of the map.
     */
    static float FindGroundY(float worldX, const Tilemap& map);

    /**
     * AdjustSpawnY
     * ------------
     * Ensures an entity does not spawn inside or below solid terrain.
     * If the entity's bounding box intersects ground, the spawn Y is
     * lifted or clamped to a safe position.
     *
     * Parameters:
     *   spawnX       : Intended world‑space spawn X (feet position).
     *   spawnY       : Intended world‑space spawn Y (feet position).
     *   entityHeight : Height of the entity's collision box.
     *   map          : Tilemap used to determine ground height.
     *
     * Returns:
     *   A corrected Y coordinate that guarantees the entity starts above
     *   ground. If the original spawn is valid, returns spawnY unchanged.
     */
    static float AdjustSpawnY(float spawnX,
                              float spawnY,
                              float entityHeight,
                              const Tilemap& map);
};
