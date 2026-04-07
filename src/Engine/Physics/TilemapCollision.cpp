#include <iostream>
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
 * ============================================================================
 */

namespace Game
{

// -----------------------------------------------------------------------------
// FetchMetadata (internal helper)
// -----------------------------------------------------------------------------
TileMetadata TilemapCollision::FetchMetadata(std::size_t layerIndex,
                                             int worldX, int worldY) const noexcept
{

    std::cout << "TILEMAPCOLLISION, FetchMetadata: layer=" << layerIndex
              << " world=(" << worldX << "," << worldY << ")"
              << std::endl;


    if (!m_world)
        return TileMetadata{};

    std::cout << "TILEMAPCOLLISION MARK!" << std::endl;

    // 1. Get tile ID from world grid
    const int tileID = m_world->GetTileIDAtWorld(layerIndex, worldX, worldY);


    // temporary debug logging


    Game::DebugOverlay::Get().LogInfo(
        "collision",
        "FetchMetadata: layer=" + std::to_string(layerIndex) +
        " world=(" + std::to_string(worldX) + "," + std::to_string(worldY) + ")" +
        " tileID=" + std::to_string(tileID)
    );


    Game::DebugOverlay::Get().LogInfo(
        "collision",
        "tileID=" + std::to_string(tileID)
    );

    // end temporary debug logging




    if (tileID < 0)
        return TileMetadata{};

    // 2. Resolve tilesetId from the tilemap at this world coordinate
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
bool TilemapCollision::IsSolidAtWorld(std::size_t layerIndex,
                                      int worldX, int worldY) const noexcept
{

    // temporary debug logging
    std::cout << "IsSolidAtWorld CALLED: layer=" << layerIndex
              << " world=(" << worldX << "," << worldY << ")\n";

    // end temporary debug logging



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
