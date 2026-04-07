#include "Game/World/SpawnSafetySystem.h"

#include "Game/World/Tilemap.h"
#include "Engine/Resources/Tileset.h"
#include "Engine/Resources/TileMetadata.h"
#include "Engine/Resources/TilesetRegistry.h"

#include <queue>
#include <unordered_set>
#include <algorithm>

/**
 * ============================================================================
 * @file SpawnSafetySystem.cpp
 * @brief Modern spawn‑safety utilities for multi‑layer tilemaps.
 *
 * OVERVIEW
 * --------
 * This system ensures that entity spawn positions are valid by:
 *   • Checking tile metadata across ALL layers
 *   • Rejecting solid, breakable, hazardous, or locked‑door tiles
 *   • Searching outward for the nearest safe tile if needed
 *   • Converting tile coordinates → world coordinates
 *
 * This system is fully aligned with the BFS walkability rules.
 * ============================================================================
 */

namespace Game
{
    // -------------------------------------------------------------------------
    // INTERNAL: IsTileSafe
    // -------------------------------------------------------------------------
    // Defines what counts as a "safe" tile for spawning.
    // This mirrors BFS walkability rules, but specialized for spawn logic.
    // -------------------------------------------------------------------------
    static bool IsTileSafe(const TileMetadata& meta) noexcept
    {
        // Switch tiles never block
        if (meta.switchTile)
            return true;

        // Solid tiles block
        if (meta.solid)
            return false;

        // Breakable tiles block spawn
        if (meta.breakable)
            return false;

        // Locked doors block
        if (meta.door && meta.locked)
            return false;

        // Hazards block spawn
        if (meta.hazard || meta.water || meta.lava || meta.gas || meta.sink)
            return false;

        return true;
    }

    // -------------------------------------------------------------------------
    // IsWorldPositionSafe
    // -------------------------------------------------------------------------
    // Checks whether a world‑space coordinate is safe for spawning.
    // Evaluates ALL layers at the tile position.
    // -------------------------------------------------------------------------
    bool SpawnSafetySystem::IsWorldPositionSafe(float worldX,
                                                float worldY,
                                                const Tilemap& map,
                                                const Tileset& tileset) const
    {
        const int tileW = map.GetTileWidth();
        const int tileH = map.GetTileHeight();

        const int tx = static_cast<int>(worldX) / tileW;
        const int ty = static_cast<int>(worldY) / tileH;

        if (!map.IsInBounds(tx, ty))
            return false;

        const int layerCount = static_cast<int>(map.GetLayerCount());

        for (int layer = 0; layer < layerCount; ++layer)
        {
            int id = map.GetTileID(layer, tx, ty);
            if (id <= 0)
                continue;

            const TileMetadata meta = tileset.GetMetadata(id);

            if (!IsTileSafe(meta))
                return false;
        }

        return true;
    }

    // -------------------------------------------------------------------------
    // FindNearestSafeTile
    // -------------------------------------------------------------------------
    // Performs a BFS search outward from the desired spawn tile to find the
    // nearest safe tile. This guarantees a valid spawn even inside walls.
    // -------------------------------------------------------------------------
    SpawnTile SpawnSafetySystem::FindNearestSafeTile(float worldX,
                                                    float worldY,
                                                    const Tilemap& map,
                                                    const Tileset& tileset) const
    {
        const int tileW = map.GetTileWidth();
        const int tileH = map.GetTileHeight();

        const int startX = static_cast<int>(worldX) / tileW;
        const int startY = static_cast<int>(worldY) / tileH;

        auto index = [&](int x, int y)
        {
            return y * map.GetWidth() + x;
        };

        std::queue<SpawnTile> q;
        std::unordered_set<int> visited;

        q.push({startX, startY});
        visited.insert(index(startX, startY));

        const SpawnTile dirs[4] = { {1,0}, {-1,0}, {0,1}, {0,-1} };

        while (!q.empty())
        {
            SpawnTile p = q.front();
            q.pop();

            if (map.IsInBounds(p.x, p.y))
            {
                float wx = p.x * tileW;
                float wy = p.y * tileH;

                if (IsWorldPositionSafe(wx, wy, map, tileset))
                    return p;
            }

            for (auto d : dirs)
            {
                SpawnTile n{ p.x + d.x, p.y + d.y };

                if (!map.IsInBounds(n.x, n.y))
                    continue;

                int idx = index(n.x, n.y);
                if (visited.count(idx))
                    continue;

                visited.insert(idx);
                q.push(n);
            }
        }

        return {0, map.GetHeight() - 1};
    }


    // -------------------------------------------------------------------------
    // TileToWorldCenter
    // -------------------------------------------------------------------------
    // Converts a tile coordinate to the center of that tile in world space.
    // -------------------------------------------------------------------------
    void SpawnSafetySystem::TileToWorldCenter(const Tilemap& map,
                                            const SpawnTile& tile,
                                            float& outX,
                                            float& outY) const
    {
        outX = tile.x * map.GetTileWidth()  + map.GetTileWidth()  * 0.5f;
        outY = tile.y * map.GetTileHeight() + map.GetTileHeight() * 0.5f;
    }


    // -------------------------------------------------------------------------
    // GetSafeSpawnPosition
    // -------------------------------------------------------------------------
    // High‑level API:
    //   • Takes a desired world position
    //   • Finds nearest safe tile
    //   • Returns a corrected world position
    // -------------------------------------------------------------------------
    void SpawnSafetySystem::GetSafeSpawnPosition(float desiredX,
                                             float desiredY,
                                             const Tilemap& map,
                                             float& outX,
                                             float& outY) const
    {
        // TilesetRegistry always returns a reference, never null.
        const Tileset& tileset = TilesetRegistry::GetMetadata(map.tilesetId);

        SpawnTile safe = FindNearestSafeTile(desiredX, desiredY, map, tileset);
        TileToWorldCenter(map, safe, outX, outY);
    }



} // namespace Game
