#pragma once

/**
 * ============================================================================
 * @file WorldGrid.h
 * @brief Chunk‑based world storage for Tilemaps.
 *
 * OVERVIEW
 * --------
 * WorldGrid stores Tilemap chunks arranged in a fixed grid. It provides:
 *   • safe chunk lookup
 *   • world‑space → chunk → tile coordinate conversion
 *   • strict alignment enforcement
 *
 * WorldGrid does NOT:
 *   • load files
 *   • perform rendering
 *   • perform collision logic
 *
 * TilemapCollision uses WorldGrid to:
 *   • find the Tilemap at a world coordinate
 *   • retrieve tile IDs for metadata lookup via TilesetRegistry
 *
 * ============================================================================
 */

#include <vector>
#include <cstddef>
#include <optional>
#include "Game/World/Tilemap.h"
#include "Game/World/WorldNode.h"

namespace Game
{

class WorldGrid
{
public:
    void Initialize(int chunksX, int chunksY,
                    int chunkWidthPx, int chunkHeightPx);

    void InitializePlaced();

    void AddPlacedChunk(Tilemap&& map, int worldX, int worldY);

    // Chunk access
    void      SetChunk(int chunkX, int chunkY, Tilemap&& map);
    Tilemap*       GetChunk(int chunkX, int chunkY) noexcept;
    const Tilemap* GetChunk(int chunkX, int chunkY) const noexcept;

    // World‑space chunk lookup
    Tilemap*       GetChunkAtWorld(int worldX, int worldY) noexcept;
    const Tilemap* GetChunkAtWorld(int worldX, int worldY) const noexcept;
    bool GetChunkCoordsAtWorld(int worldX, int worldY,
                               int& outChunkX, int& outChunkY) const noexcept;

    int GetChunkCountX() const noexcept { return m_chunksX; }
    int GetChunkCountY() const noexcept { return m_chunksY; }

    /**
     * @brief Retrieve the Tilemap at a world coordinate.
     *
     * This is used by TilemapCollision to determine which tilesetId applies
     * to a given world‑space pixel coordinate.
     */
    const Tilemap* GetTilemapAtWorld(int worldX, int worldY) const noexcept;

    /**
     * @brief Retrieve the Tilemap backing a RoomGraph node.
     *
     * WorldNode stores tile-space coordinates. Tilemap stores pixel-space
     * coordinates, so this method performs the conversion using each Tilemap's
     * own tile size.
     */
    const Tilemap* GetTilemapForNode(const WorldNode& node) const noexcept;

    // Tile lookup
    int GetTileIDAtWorld(std::size_t layerIndex,
                         int worldX, int worldY) const noexcept;

    // Bulk load (strict alignment)
    void LoadFromTilemaps(std::vector<Tilemap>&& maps);

    // Export a copy of all chunks for save serialization.
    std::vector<Tilemap> ExportChunks() const;

    // Dimensions
    int GetWorldWidthPx()  const noexcept { return m_worldWidthPx; }
    int GetWorldHeightPx() const noexcept { return m_worldHeightPx; }

    // Global / scene backdrop
    int globalBackdropId = 0;  ///< Scene-wide backdrop ID (0 = none)

private:
    bool IsChunkInBounds(int cx, int cy) const noexcept;

private:
    struct ChunkSlot
    {
        std::optional<Tilemap> map;  // empty = no chunk

        ChunkSlot() = default;
        ChunkSlot(Tilemap&& m) : map(std::move(m)) {}
    };

    struct PlacedChunk
    {
        Tilemap map;
    };

    int m_chunksX       = 0;
    int m_chunksY       = 0;
    int m_chunkWidthPx  = 0;
    int m_chunkHeightPx = 0;

    int m_worldWidthPx  = 0;
    int m_worldHeightPx = 0;

    std::vector<ChunkSlot> m_chunks;
    std::vector<PlacedChunk> m_placedChunks;
    bool m_usePlacedChunks = false;
};

} // namespace Game
