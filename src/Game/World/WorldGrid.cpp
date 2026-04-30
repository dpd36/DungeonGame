#include "WorldGrid.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Game/World/Tilemap.h"
#include "Game/World/WorldNode.h"

#include <iostream>
#include <stdexcept>
#include <algorithm>

/**
 * ============================================================================
 * @file WorldGrid.cpp
 * @brief Implementation of chunk‑based world storage.
 *
 * OVERVIEW
 * --------
 * WorldGrid stores Tilemap chunks arranged in a fixed 2D grid. It provides:
 *   • Safe chunk access (by chunk coords or world‑space pixel coords)
 *   • Safe tile ID sampling
 *   • Strict chunk alignment enforcement
 *
 * WorldGrid performs NO file I/O and contains NO spawn logic.
 *
 * Chunks are stored in ChunkSlot objects, each containing:
 *   • std::optional<Tilemap> map  (empty = no chunk)
 *
 * This ensures:
 *   • Default‑constructible ChunkSlot
 *   • Deterministic behavior
 *   • No heap allocations or raw pointers
 * ============================================================================
 */

namespace Game
{
    // -----------------------------------------------------------------------------
    // Initialize
    // -----------------------------------------------------------------------------
    void WorldGrid::Initialize(int chunksX, int chunksY,
                               int chunkWidthPx, int chunkHeightPx)
    {
        if (chunksX <= 0 || chunksY <= 0)
        {
            DebugOverlay::Get().LogError(
                "world",
                "WorldGrid::Initialize - Invalid chunk grid: " +
                std::to_string(chunksX) + "x" + std::to_string(chunksY)
            );
            throw std::runtime_error("WorldGrid: Invalid chunk grid dimensions.");
        }

        if (chunkWidthPx <= 0 || chunkHeightPx <= 0)
        {
            DebugOverlay::Get().LogError(
                "world",
                "WorldGrid::Initialize - Invalid chunk pixel size: " +
                std::to_string(chunkWidthPx) + "x" + std::to_string(chunkHeightPx)
            );
            throw std::runtime_error("WorldGrid: Invalid chunk pixel size.");
        }

        m_chunksX       = chunksX;
        m_chunksY       = chunksY;
        m_chunkWidthPx  = chunkWidthPx;
        m_chunkHeightPx = chunkHeightPx;

        m_worldWidthPx  = m_chunksX * m_chunkWidthPx;
        m_worldHeightPx = m_chunksY * m_chunkHeightPx;

        // ChunkSlot is default‑constructible because it uses std::optional<Tilemap>
        m_chunks.clear();
        m_chunks.resize(static_cast<std::size_t>(m_chunksX * m_chunksY));
    }

    void WorldGrid::InitializePlaced()
    {
        m_chunksX = 0;
        m_chunksY = 0;
        m_chunkWidthPx = 0;
        m_chunkHeightPx = 0;

        m_worldWidthPx = 0;
        m_worldHeightPx = 0;

        m_chunks.clear();
        m_placedChunks.clear();
        m_usePlacedChunks = true;
    }

    // -----------------------------------------------------------------------------
    // IsChunkInBounds
    // -----------------------------------------------------------------------------
    bool WorldGrid::IsChunkInBounds(int cx, int cy) const noexcept
    {
        return cx >= 0 && cx < m_chunksX &&
               cy >= 0 && cy < m_chunksY;
    }

    // -----------------------------------------------------------------------------
    // SetChunk
    // -----------------------------------------------------------------------------
    void WorldGrid::SetChunk(int chunkX, int chunkY, Tilemap&& map)
    {
        if (!IsChunkInBounds(chunkX, chunkY))
        {
            DebugOverlay::Get().LogError(
                "world",
                "WorldGrid::SetChunk - Chunk coordinates out of range: (" +
                std::to_string(chunkX) + ", " + std::to_string(chunkY) + ")"
            );
            throw std::out_of_range("WorldGrid::SetChunk - chunk coordinates out of range.");
        }

        const std::size_t index =
            static_cast<std::size_t>(chunkY) * m_chunksX + chunkX;

        if (m_chunks[index].map.has_value())
        {
            DebugOverlay::Get().LogError(
                "world",
                "WorldGrid::SetChunk - Duplicate chunk placement at (" +
                std::to_string(chunkX) + ", " + std::to_string(chunkY) + ")"
            );
            throw std::runtime_error("WorldGrid: Duplicate chunk placement.");
        }

        // Compute world‑space origin for this chunk
        const int worldX = chunkX * m_chunkWidthPx;
        const int worldY = chunkY * m_chunkHeightPx;

        map.worldX = worldX;
        map.worldY = worldY;

        // Store chunk into optional
        m_chunks[index].map = std::move(map);
    }

    void WorldGrid::AddPlacedChunk(Tilemap&& map, int worldX, int worldY)
    {
        map.worldX = worldX;
        map.worldY = worldY;

        const int right =
            worldX + map.GetWidth() * map.GetTileWidth();

        const int bottom =
            worldY + map.GetHeight() * map.GetTileHeight();

        m_worldWidthPx = std::max(m_worldWidthPx, right);
        m_worldHeightPx = std::max(m_worldHeightPx, bottom);

        m_placedChunks.push_back(PlacedChunk{std::move(map)});
    }

    // -----------------------------------------------------------------------------
    // GetChunk (mutable)
    // -----------------------------------------------------------------------------
    Tilemap* WorldGrid::GetChunk(int chunkX, int chunkY) noexcept
    {
        if (!IsChunkInBounds(chunkX, chunkY))
            return nullptr;

        const std::size_t index =
            static_cast<std::size_t>(chunkY) * m_chunksX + chunkX;

        ChunkSlot& slot = m_chunks[index];
        return slot.map ? &(*slot.map) : nullptr;
    }

    // -----------------------------------------------------------------------------
    // GetChunk (const)
    // -----------------------------------------------------------------------------
    const Tilemap* WorldGrid::GetChunk(int chunkX, int chunkY) const noexcept
    {
        if (!IsChunkInBounds(chunkX, chunkY))
            return nullptr;

        const std::size_t index =
            static_cast<std::size_t>(chunkY) * m_chunksX + chunkX;

        const ChunkSlot& slot = m_chunks[index];
        return slot.map ? &(*slot.map) : nullptr;
    }

    // -----------------------------------------------------------------------------
    // GetChunkAtWorld
    // -----------------------------------------------------------------------------
    Tilemap* WorldGrid::GetChunkAtWorld(int worldX, int worldY) noexcept
    {
        if (m_usePlacedChunks)
        {
            for (auto& placed : m_placedChunks)
            {
                Tilemap& chunk = placed.map;
    
                const int left = chunk.worldX;
                const int top = chunk.worldY;
                const int right = left + chunk.GetWidth() * chunk.GetTileWidth();
                const int bottom = top + chunk.GetHeight() * chunk.GetTileHeight();
    
                if (worldX >= left && worldX < right &&
                    worldY >= top && worldY < bottom)
                {
                    return &chunk;
                }
            }
    
            return nullptr;
        }
    
        int cx = 0;
        int cy = 0;
        if (!GetChunkCoordsAtWorld(worldX, worldY, cx, cy))
            return nullptr;
    
        return GetChunk(cx, cy);
    }

    const Tilemap* WorldGrid::GetChunkAtWorld(int worldX, int worldY) const noexcept
    {
        if (m_usePlacedChunks)
        {
            for (const auto& placed : m_placedChunks)
            {
                const Tilemap& chunk = placed.map;
    
                const int left = chunk.worldX;
                const int top = chunk.worldY;
                const int right = left + chunk.GetWidth() * chunk.GetTileWidth();
                const int bottom = top + chunk.GetHeight() * chunk.GetTileHeight();
    
                if (worldX >= left && worldX < right &&
                    worldY >= top && worldY < bottom)
                {
                    return &chunk;
                }
            }
    
            return nullptr;
        }
    
        int cx = 0;
        int cy = 0;
        if (!GetChunkCoordsAtWorld(worldX, worldY, cx, cy))
            return nullptr;
    
        return GetChunk(cx, cy);
    }

    bool WorldGrid::GetChunkCoordsAtWorld(int worldX, int worldY,
                                          int& outChunkX, int& outChunkY) const noexcept
    {
        if (worldX < 0 || worldY < 0)
            return false;

        for (int cy = 0; cy < m_chunksY; ++cy)
        {
            for (int cx = 0; cx < m_chunksX; ++cx)
            {
                const Tilemap* chunk = GetChunk(cx, cy);
                if (!chunk)
                    continue;

                const int left = chunk->worldX;
                const int top = chunk->worldY;
                const int right = left + chunk->GetWidth() * chunk->GetTileWidth();
                const int bottom = top + chunk->GetHeight() * chunk->GetTileHeight();

                if (worldX >= left && worldX < right &&
                    worldY >= top && worldY < bottom)
                {
                    outChunkX = cx;
                    outChunkY = cy;
                    return true;
                }
            }
        }

        return false;
    }

    // -----------------------------------------------------------------------------
    // GetTileIDAtWorld
    // -----------------------------------------------------------------------------
    int WorldGrid::GetTileIDAtWorld(std::size_t layerIndex,
                                    int worldX, int worldY) const noexcept
    {
        if (worldX < 0 || worldY < 0)
            return -1;

        if (m_usePlacedChunks)
        {
            const Tilemap* chunk = GetChunkAtWorld(worldX, worldY);
            if (!chunk)
                return -1;
        
            const int tileWidth = chunk->GetTileWidth();
            const int tileHeight = chunk->GetTileHeight();
        
            if (tileWidth <= 0 || tileHeight <= 0)
                return -1;
        
            const int localX = (worldX - chunk->worldX) / tileWidth;
            const int localY = (worldY - chunk->worldY) / tileHeight;
        
            if (!chunk->IsInBounds(localX, localY))
                return -1;
        
            return chunk->GetTileID(layerIndex, localX, localY);
        }

        int cx = 0;
        int cy = 0;
        if (!GetChunkCoordsAtWorld(worldX, worldY, cx, cy))
            return -1;

        const Tilemap* chunk = GetChunk(cx, cy);
        if (!chunk)
            return -1;

        const int tileWidth  = chunk->GetTileWidth();
        const int tileHeight = chunk->GetTileHeight();

        if (tileWidth <= 0 || tileHeight <= 0)
            return -1;

        const int localX = (worldX - chunk->worldX) / tileWidth;
        const int localY = (worldY - chunk->worldY) / tileHeight;

        if (!chunk->IsInBounds(localX, localY))
            return -1;

        return chunk->GetTileID(layerIndex, localX, localY);
    }

    // -----------------------------------------------------------------------------
    // LoadFromTilemaps (STRICT ALIGNMENT)
    // -----------------------------------------------------------------------------
    void WorldGrid::LoadFromTilemaps(std::vector<Tilemap>&& maps)
    {
        for (Tilemap& map : maps)
        {
            // Strict alignment check
            if (map.worldX % m_chunkWidthPx != 0 ||
                map.worldY % m_chunkHeightPx != 0)
            {
                DebugOverlay::Get().LogError(
                    "world",
                    "WorldGrid::LoadFromTilemaps - Misaligned Tilemap at (" +
                    std::to_string(map.worldX) + ", " +
                    std::to_string(map.worldY) + "). Expected multiples of (" +
                    std::to_string(m_chunkWidthPx) + ", " +
                    std::to_string(m_chunkHeightPx) + ")"
                );
                throw std::runtime_error("WorldGrid: Misaligned Tilemap.");
            }

            const int cx = map.worldX / m_chunkWidthPx;
            const int cy = map.worldY / m_chunkHeightPx;

            if (!IsChunkInBounds(cx, cy))
            {
                DebugOverlay::Get().LogError(
                    "world",
                    "WorldGrid::LoadFromTilemaps - Tilemap out of grid bounds at chunk (" +
                    std::to_string(cx) + ", " + std::to_string(cy) + ")"
                );
                throw std::runtime_error("WorldGrid: Tilemap out of bounds.");
            }

            SetChunk(cx, cy, std::move(map));
        }
    }

    std::vector<Tilemap> WorldGrid::ExportChunks() const
    {
        std::vector<Tilemap> out;

        if (m_usePlacedChunks)
        {
            out.reserve(m_placedChunks.size());
            for (const auto& placed : m_placedChunks)
                out.push_back(placed.map);
            return out;
        }

        out.reserve(m_chunks.size());
        for (const auto& slot : m_chunks)
        {
            if (slot.map.has_value())
                out.push_back(*slot.map);
        }

        return out;
    }

    // -----------------------------------------------------------------------------
    // GetTilemapAtWorld
    // -----------------------------------------------------------------------------
    const Tilemap* WorldGrid::GetTilemapAtWorld(int worldX, int worldY) const noexcept
    {
        return GetChunkAtWorld(worldX, worldY);
    }
    
    // -----------------------------------------------------------------------------
    // GetTilemapForNode
    // -----------------------------------------------------------------------------
    const Tilemap* WorldGrid::GetTilemapForNode(const WorldNode& node) const noexcept
    {
        if (m_usePlacedChunks)
        {
            for (const auto& placed : m_placedChunks)
            {
                const Tilemap& chunk = placed.map;
    
                const int tileW = chunk.GetTileWidth();
                const int tileH = chunk.GetTileHeight();
    
                if (tileW <= 0 || tileH <= 0)
                    continue;
    
                const int expectedWorldX = node.worldTileX * tileW;
                const int expectedWorldY = node.worldTileY * tileH;
    
                if (chunk.worldX == expectedWorldX &&
                    chunk.worldY == expectedWorldY &&
                    chunk.GetWidth() == node.widthTiles &&
                    chunk.GetHeight() == node.heightTiles)
                {
                    return &chunk;
                }
            }
    
            return nullptr;
        }
    
        for (int cy = 0; cy < m_chunksY; ++cy)
        {
            for (int cx = 0; cx < m_chunksX; ++cx)
            {
                const Tilemap* chunk = GetChunk(cx, cy);
                if (!chunk)
                    continue;
    
                const int tileW = chunk->GetTileWidth();
                const int tileH = chunk->GetTileHeight();
    
                if (tileW <= 0 || tileH <= 0)
                    continue;
    
                const int expectedWorldX = node.worldTileX * tileW;
                const int expectedWorldY = node.worldTileY * tileH;
    
                if (chunk->worldX == expectedWorldX &&
                    chunk->worldY == expectedWorldY &&
                    chunk->GetWidth() == node.widthTiles &&
                    chunk->GetHeight() == node.heightTiles)
                {
                    return chunk;
                }
            }
        }
    
        return nullptr;
    }
    
    } // namespace Game