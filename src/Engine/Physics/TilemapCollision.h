#pragma once

/**
 * ============================================================================
 * @file TilemapCollision.h
 * @brief Read‑only collision oracle over WorldGrid + Tileset metadata.
 *
 * OVERVIEW
 * --------
 * TilemapCollision is a pure lookup layer. It interprets tile IDs stored in
 * WorldGrid using the metadata defined in TilesetRegistry. It provides
 * collision and physics‑related queries in world‑space pixel coordinates.
 *
 * TilemapCollision performs:
 *   • world‑space → chunk → tile coordinate conversion
 *   • lookup of TileMetadata via TilesetRegistry
 *   • reporting of solid, hazard, slope, friction, and other metadata
 *
 * TilemapCollision does NOT:
 *   • Load files (SystemLoader handles all file I/O)
 *   • Perform physics integration (MovementSystem / PhysicsSystem)
 *   • Resolve entity collisions (CollisionSystem)
 *   • Modify world or tile data
 *
 * This class is noexcept and safe for use inside physics systems.
 *
 * ============================================================================
 */

#include "Game/World/WorldGrid.h"
#include "Engine/Resources/TilesetRegistry.h"
#include <cstddef>

namespace Game
{
    class TilemapCollision
    {
    public:
        /**
         * @brief Construct a read‑only collision oracle.
         *
         * @param world Pointer to the WorldGrid containing Tilemaps
         */
        explicit TilemapCollision(const WorldGrid* world) noexcept
            : m_world(world)
        {}

        void SetWorld(const WorldGrid* world) noexcept { m_world = world; }

        /**
         * ---------------------------------------------------------------------
         * @brief Returns TileMetadata at the given world‑space pixel coordinate.
         *
         * If the coordinate is out of bounds or invalid, returns a default
         * TileMetadata with all fields set to safe defaults.
         *
         * @param layerIndex Which tile layer to query
         * @param worldX     World‑space X coordinate in pixels
         * @param worldY     World‑space Y coordinate in pixels
         * ---------------------------------------------------------------------
         */
        TileMetadata GetMetadataAtWorld(std::size_t layerIndex,
                                        int worldX, int worldY) const noexcept;

        const WorldGrid* GetWorld() const noexcept { return m_world; }

        // ---------------------------------------------------------------------
        // Collision Queries (world‑space, in pixels)
        // ---------------------------------------------------------------------
        bool IsSolidAtWorld(std::size_t layerIndex,
                            int worldX, int worldY) const noexcept;

        bool IsHazardAtWorld(std::size_t layerIndex,
                             int worldX, int worldY) const noexcept;

        bool IsSlopeAtWorld(std::size_t layerIndex,
                            int worldX, int worldY) const noexcept;

        float GetFrictionAtWorld(std::size_t layerIndex,
                                 int worldX, int worldY) const noexcept;

    private:
        const WorldGrid* m_world = nullptr;

        /**
         * @brief Internal helper to retrieve TileMetadata safely.
         */
        TileMetadata FetchMetadata(std::size_t layerIndex,
                                   int worldX, int worldY) const noexcept;
    };
} // namespace Game
