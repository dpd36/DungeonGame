#pragma once

/**
 * ============================================================================
 * @file MultiLayerBFSValidator.h
 * @brief Multi‑layer, metadata‑driven BFS path validator for Tilemap.
 *
 * OVERVIEW
 * --------
 * MultiLayerBFSValidator determines whether a walkable path exists between two
 * grid positions on a Tilemap. It evaluates **all layers** and uses Tileset
 * metadata to determine walkability (solid, hazard, water, lava, etc.).
 *
 * This subsystem performs:
 *   • Tilemap tile ID sampling
 *   • Tileset metadata lookups (via TilesetRegistry)
 *   • BFS traversal across grid coordinates
 *
 * This subsystem NEVER:
 *   • Performs file I/O
 *   • Loads tilesets or textures
 *   • Resolves paths
 *   • Performs rendering or spawning
 *
 * It is a pure, deterministic oracle for pathfinding feasibility.
 * ============================================================================
 */

#include <vector>
#include <cstdint>
#include <optional>
#include <string>

#include "Game/World/Tilemap.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    /**
     * @brief Simple integer 2D coordinate.
     */
    struct Int2
    {
        int x = 0;
        int y = 0;

        bool operator==(const Int2& other) const noexcept
        {
            return x == other.x && y == other.y;
        }
    };

    /**
     * @brief Multi‑layer BFS validator for Tilemap walkability.
     */
    class MultiLayerBFSValidator
    {
    public:
        /**
         * @brief Configuration flags controlling walkability rules.
         */
        struct Config
        {
            // Layers to consider. If empty, all layers are used.
            std::vector<int> collisionLayers;
            bool useAllLayers = true;

            // Metadata flags that block movement.
            bool blockSolid       = true;
            bool blockHazard      = true;
            bool blockWater       = false;
            bool blockLava        = true;
            bool blockGas         = false;
            bool blockSink        = true;
            bool blockBreakable   = true;
            bool blockLockedDoors = true;

            // One‑way platforms (game‑specific behavior).
            bool allowPlatforms = true;

            // Optional debug logging.
            bool debug = false;
        };

    public:
        explicit MultiLayerBFSValidator(Config cfg)
            : m_config(std::move(cfg))
        {}

        /**
         * @brief Returns true if a walkable path exists from start → goal.
         *
         * @param map   Tilemap to evaluate.
         * @param start Start tile (grid coordinates).
         * @param goal  Goal tile (grid coordinates).
         */
        bool HasPath(const Tilemap& map, Int2 start, Int2 goal) const;

    private:
        /**
         * @brief Returns true if the tile at (x, y) is walkable across all layers.
         */
        bool IsWalkable(const Tilemap& map,
                        const Tileset& tileset,
                        int x, int y) const;

        void Debug(const std::string& msg) const
        {
            if (m_config.debug)
                Log::Debug(std::string("[MultiLayerBFS] ") + msg);
        }

    private:
        Config m_config;
    };

} // namespace Game
