#include "Game/World/SpawnSafetySystem.h"

/**
 * FindGroundY(float worldX, const Tilemap& map)
 * ---------------------------------------------
 * Scans downward through the tilemap column at the given world X coordinate
 * and returns the world‑space Y position of the first solid tile.
 *
 * Purpose:
 *   - Determine the ground height at a specific horizontal position.
 *   - Used by spawn logic to ensure entities never spawn inside terrain.
 *
 * Parameters:
 *   worldX : World‑space X coordinate to sample.
 *   map    : Tilemap containing collision metadata.
 *
 * Returns:
 *   World‑space Y coordinate of the top of the first solid tile.
 *   If no solid tile exists in this column, returns the bottom of the map.
 *
 * Notes:
 *   - Supports rectangular tiles (tileWidth != tileHeight).
 *   - Solidity is stored on Tile (tile.isSolid).
 *   - Bounds are clamped to prevent out‑of‑range tile access.
 */

float SpawnSafetySystem::FindGroundY(float worldX, const Tilemap& map)
{
    const int tileW = map.GetTileWidth();
    const int tileH = map.GetTileHeight();
    const int mapW  = map.GetWidth();
    const int mapH  = map.GetHeight();

    int tileX = static_cast<int>(worldX) / tileW;
    if (tileX < 0)     tileX = 0;
    if (tileX >= mapW) tileX = mapW - 1;

    // Scan downward for the FIRST solid tile
    for (int tileY = 0; tileY < mapH; ++tileY)
    {
        const Tile& tile = map.GetTile(tileX, tileY);
        if (tile.isSolid)
        {
            // Return the TOP of the solid tile
            return tileY * tileH;
        }
    }

    // No solid tile → ground is bottom of map
    return mapH * tileH;
}


/**
 * AdjustSpawnY(float spawnX, float spawnY, float entityHeight, const Tilemap& map)
 * -------------------------------------------------------------------------------
 * Ensures an entity does not spawn inside or below solid terrain.
 *
 * Purpose:
 *   - Apply a "spawn safety net" that lifts entities above ground if needed.
 *   - Prevents invalid spawn states (falling forever, stuck in tiles, etc.).
 *
 * Behavior:
 *   - Computes ground height at spawnX.
 *   - If the entity's top is below ground, moves it upward.
 *   - Otherwise returns the original spawnY unchanged.
 */


float SpawnSafetySystem::AdjustSpawnY(float spawnX,
                                      float spawnY,
                                      float entityHeight,
                                      const Tilemap& map)
{
    float groundY = FindGroundY(spawnX, map);

    // spawnY is the entity feet position (bottom)
    // If the bottom is below ground, clamp to ground.
    if (spawnY > groundY)
        return groundY;

    // Otherwise leave it alone
    return spawnY;
}



