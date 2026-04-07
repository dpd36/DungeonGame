/**
 * ============================================================================
 * @file MultiLayerBFSValidator.cpp
 * @brief Implementation of multi‑layer BFS path validation.
 *
 * This subsystem evaluates walkability using:
 *   • Tilemap tile IDs
 *   • Tileset metadata (via TilesetRegistry)
 *
 * It performs no file I/O and no rendering.
 * ============================================================================
 */

#include "Game/World/Generation/MultiLayerBFSValidator.h"
#include "Engine/Resources/TilesetRegistry.h"

#include <queue>
#include <stdexcept>

namespace Game
{
    bool MultiLayerBFSValidator::HasPath(const Tilemap& map,
                                         Int2 start,
                                         Int2 goal) const
    {
        // ---------------------------------------------------------------------
        // Bounds check
        // ---------------------------------------------------------------------
        if (!map.IsInBounds(start.x, start.y) ||
            !map.IsInBounds(goal.x,  goal.y))
        {
            Debug("Start or goal out of bounds");
            return false;
        }

        // ---------------------------------------------------------------------
        // Retrieve tileset metadata
        // ---------------------------------------------------------------------
        const Tileset& tileset = TilesetRegistry::GetMetadata(map.tilesetId);

        const int w = map.GetWidth();
        const int h = map.GetHeight();

        auto index = [w](int x, int y)
        {
            return y * w + x;
        };

        std::vector<uint8_t> visited(static_cast<std::size_t>(w * h), 0);

        // ---------------------------------------------------------------------
        // Validate start/goal walkability
        // ---------------------------------------------------------------------
        if (!IsWalkable(map, tileset, start.x, start.y) ||
            !IsWalkable(map, tileset, goal.x,  goal.y))
        {
            Debug("Start or goal not walkable");
            return false;
        }

        // ---------------------------------------------------------------------
        // BFS traversal
        // ---------------------------------------------------------------------
        std::queue<Int2> q;
        q.push(start);
        visited[static_cast<std::size_t>(index(start.x, start.y))] = 1;

        const Int2 dirs[4] = { {1,0}, {-1,0}, {0,1}, {0,-1} };

        while (!q.empty())
        {
            Int2 p = q.front();
            q.pop();

            if (p == goal)
            {
                Debug("Path found");
                return true;
            }

            for (auto d : dirs)
            {
                int nx = p.x + d.x;
                int ny = p.y + d.y;

                if (!map.IsInBounds(nx, ny))
                    continue;

                int idx = index(nx, ny);
                if (visited[static_cast<std::size_t>(idx)])
                    continue;

                if (!IsWalkable(map, tileset, nx, ny))
                    continue;

                visited[static_cast<std::size_t>(idx)] = 1;
                q.push({nx, ny});
            }
        }

        Debug("No path found");
        return false;
    }

    bool MultiLayerBFSValidator::IsWalkable(const Tilemap& map,
                                            const Tileset& tileset,
                                            int x, int y) const
    {
        const int layerCount = static_cast<int>(map.GetLayerCount());

        for (int layer = 0; layer < layerCount; ++layer)
        {
            int id = map.GetTileID(static_cast<std::size_t>(layer), x, y);
            if (id < 0)
                continue;

            // Tileset metadata is stored in a vector
            const TileMetadata& meta = tileset.tiles[id];

            // ------------------------------------------------------------
            // BASIC COLLISION
            // ------------------------------------------------------------
            if (m_config.blockSolid && meta.solid)
                return false;

            // ------------------------------------------------------------
            // ENVIRONMENTAL HAZARDS
            // ------------------------------------------------------------
            if (m_config.blockHazard && meta.hazard)
                return false;

            if (m_config.blockWater && meta.water)
                return false;

            if (m_config.blockLava && meta.lava)
                return false;

            if (m_config.blockGas && meta.gas)
                return false;

            if (m_config.blockSink && meta.sink)
                return false;

            // ------------------------------------------------------------
            // BREAKABLE TILES
            // ------------------------------------------------------------
            if (m_config.blockBreakable && meta.breakable)
                return false;

            // ------------------------------------------------------------
            // DOORS
            // ------------------------------------------------------------
            if (meta.door)
            {
                if (m_config.blockLockedDoors && meta.locked)
                    return false;

                continue; // unlocked doors do not block
            }

            // ------------------------------------------------------------
            // SWITCHES
            // ------------------------------------------------------------
            if (meta.switchTile)
                continue; // switches never block
        }

        return true;
    }

} // namespace Game
