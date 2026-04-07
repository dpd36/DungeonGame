#include "Engine/Physics/TilemapCollision.h"
#include "Engine/DebugSystem/DebugOverlay.h"

/**
 * ============================================================================
 * @file TilemapCollision.cpp
 * @brief Implementation of read‑only collision metadata queries.
 *
 * OVERVIEW
 * --------
 * TilemapCollision is a pure lookup layer. It converts world‑space pixel
 * coordinates into TileMetadata by querying WorldGrid and TilesetRegistry.
 *
 * TilemapCollision performs:
 *   • world‑space → chunk → tile coordinate conversion
 *   • lookup of TileMetadata via TilesetRegistry
 *   • safe, noexcept collision‑related queries
 *
 * This subsystem performs **no physics**, **no rendering**, and **no mutation**.
 * It is a read‑only oracle used by CollisionSystem and PhysicsPostSystem.
 *
 * ============================================================================
 */

namespace Game
{

// -----------------------------------------------------------------------------
// FetchMetadata (internal helper)
// -----------------------------------------------------------------------------
// Performs the actual tile lookup. All public collision queries delegate here.
// Returns an empty TileMetadata{} on any failure (invalid world, tile, or map).
// -----------------------------------------------------------------------------
TileMetadata TilemapCollision::FetchMetadata(std::size_t layerIndex,
                                             int worldX, int worldY) const noexcept
{
    if (!m_world)
        return TileMetadata{};

    // 1. Get tile ID from world grid
    const int tileID = m_world->GetTileIDAtWorld(layerIndex, worldX, worldY);
    if (tileID < 0)
        return TileMetadata{};

    // 2. Resolve which tilemap this world coordinate belongs to
    const Tilemap* map = m_world->GetTilemapAtWorld(worldX, worldY);
    if (!map)
        return TileMetadata{};

    const int tilesetId = map->tilesetId;

    // 3. Lookup metadata from TilesetRegistry
    try
    {
        const Tileset& ts = TilesetRegistry::GetMetadata(tilesetId);
        return ts.GetMetadata(static_cast<std::size_t>(tileID));
    }
    catch (...)
    {
        // Any failure returns a safe, empty metadata object
        return TileMetadata{};
    }
}

// -----------------------------------------------------------------------------
// GetMetadataAtWorld (public API)
// -----------------------------------------------------------------------------
TileMetadata TilemapCollision::GetMetadataAtWorld(std::size_t layerIndex,
                                                  int worldX, int worldY) const noexcept
{
    return FetchMetadata(layerIndex, worldX, worldY);
}

// -----------------------------------------------------------------------------
// Collision Queries
// -----------------------------------------------------------------------------
// These are thin wrappers around FetchMetadata. They never throw and always
// return a safe default value when metadata is missing.
// -----------------------------------------------------------------------------
bool TilemapCollision::IsSolidAtWorld(std::size_t layerIndex,
                                      int worldX, int worldY) const noexcept
{
    return FetchMetadata(layerIndex, worldX, worldY).solid;
}

bool TilemapCollision::IsHazardAtWorld(std::size_t layerIndex,
                                       int worldX, int worldY) const noexcept
{
    return FetchMetadata(layerIndex, worldX, worldY).hazard;
}

bool TilemapCollision::IsSlopeAtWorld(std::size_t layerIndex,
                                      int worldX, int worldY) const noexcept
{
    return FetchMetadata(layerIndex, worldX, worldY).slope;
}

float TilemapCollision::GetFrictionAtWorld(std::size_t layerIndex,
                                           int worldX, int worldY) const noexcept
{
    return FetchMetadata(layerIndex, worldX, worldY).friction;
}

} // namespace Game
