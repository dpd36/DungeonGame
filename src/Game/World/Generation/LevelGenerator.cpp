/**
 * ============================================================================
 * @file LevelGenerator.cpp
 * @brief Procedural level generator using chunk templates and biome-aware spawns.
 *
 * OVERVIEW
 * --------
 * LevelGenerator builds a level by:
 *   1) Initializing a deterministic RNG seed
 *   2) Selecting chunks per grid cell based on biomeId
 *   3) Laying out chunks in a grid
 *   4) Stitching chunk tiles into a single Tilemap
 *   5) Generating entity spawns (direct + biome pool)
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • Biomes are addressed EXCLUSIVELY by numeric biomeId (0–99).
 * • BiomeId for a chunk is chosen by BiomeSelector and/or derivable from PBBDDD.
 * • Chunk selection uses ChunkRegistry::GetChunksForBiomeId / GetRandomChunkForBiomeId.
 * • BiomeSpawnRules is called with biomeId, NOT biome name.
 * • LevelGenerator performs ZERO file I/O and ZERO path resolution.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Orchestrate the multi-stage generation pipeline
 * • Select chunk IDs per grid cell
 * • Build a unified Tilemap from chunk templates
 * • Generate SpawnRequest entries from:
 *      – Direct spawns in ChunkTemplate
 *      – BiomeSpawnRules + TileMetadata randomSpawnPool
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * • Does NOT load JSON
 * • Does NOT resolve paths
 * • Does NOT load textures or tilesets
 * • Does NOT own ChunkTemplate or tileset lifetimes
 *
 * ============================================================================
 */

#include "LevelGenerator.h"
#include "Game/World/ChunkRegistry.h"
#include "Game/System/BiomeSpawnRules.h"
#include "Game/World/TileMetadataRegistry.h"
#include "Game/World/BiomeSelector.h"
#include "Game/World/Tilemap.h"
#include "Game/World/ChunkTemplate.h"
#include "Game/World/SpawnRequest.h"

#include <unordered_map>
#include <iostream>
#include <algorithm>
#include <random>
#include <cassert>

namespace Game
{

// ============================================================================
// Constructor
// ============================================================================
LevelGenerator::LevelGenerator(int levelWidth,
                               int levelHeight,
                               int chunkWidth,
                               int chunkHeight,
                               int tileSize)
    : m_levelWidth(levelWidth)
    , m_levelHeight(levelHeight)
    , m_chunkWidth(chunkWidth)
    , m_chunkHeight(chunkHeight)
    , m_tileSize(tileSize)
    , m_tilemap(levelWidth, levelHeight, tileSize, tileSize)
{
}

// ============================================================================
// Generate
// ============================================================================
GeneratedLevel LevelGenerator::Generate(std::optional<int> seed)
{
    m_spawns.clear();
    m_layout.clear();

    InitializeSeed(seed);
    SelectChunks();
    LayoutChunks();
    BuildTilemapFromChunks();
    GenerateSpawns();

    GeneratedLevel out(m_levelWidth, m_levelHeight, m_tileSize);
    out.tilemap = std::move(m_tilemap);
    out.spawns  = std::move(m_spawns);
    out.seed    = m_seed;

    // Recreate tilemap storage for next run
    m_tilemap = Tilemap(m_levelWidth, m_levelHeight, m_tileSize, m_tileSize);

    return out;
}

// ============================================================================
// Stage 1: Seed
// ============================================================================
void LevelGenerator::InitializeSeed(std::optional<int> seed)
{
    if (seed.has_value())
        m_seed = *seed;
    else
        m_seed = static_cast<int>(std::random_device{}());

    m_rng.seed(m_seed);
    LogDebug("Seed initialized: " + std::to_string(m_seed));
}

// ============================================================================
// Stage 2: Chunk selection (by biomeId, tileset-locked)
// ============================================================================
void LevelGenerator::SelectChunks()
{
    LogDebug("Selecting chunks using deterministic per-chunk biomeId assignment...");

    const int chunksPerRow = GetChunksPerRow();
    const int rows         = GetChunkRows();
    const int totalChunks  = chunksPerRow * rows;

    m_layout.clear();
    m_layout.reserve(static_cast<std::size_t>(totalChunks));

    int placedCount   = 0;
    int fallbackUsed  = 0;
    std::unordered_map<int, int> biomeUsage; // biomeId → count

    // Locks the whole generated level to one tileset as soon as the first chunk is placed.
    std::optional<int> lockedTilesetId;

    for (int i = 0; i < totalChunks; ++i)
    {
        const int gx = i % chunksPerRow;
        const int gy = i / chunksPerRow;

        const int biomeId = BiomeSelector::GetBiomeIdForChunk(gx, gy, m_seed);

        std::optional<ChunkId> finalChunkId =
            SelectChunkIdForBiomeId(biomeId, lockedTilesetId);

        bool usedFallback = false;

        if (!finalChunkId.has_value())
        {
            finalChunkId = SelectCompatibleFallbackChunkId(lockedTilesetId);
            usedFallback = finalChunkId.has_value();

            if (usedFallback)
            {
                LogDebug(
                    "WARNING: BiomeId " + std::to_string(biomeId) +
                    " had no tileset-compatible chunk. Using compatible fallback at (" +
                    std::to_string(gx) + "," + std::to_string(gy) + ")."
                );
            }
        }

        if (!finalChunkId.has_value())
        {
            LogDebug(
                "ERROR: Could not place chunk at (" +
                std::to_string(gx) + "," + std::to_string(gy) +
                ") because no biome chunk or fallback matched the locked tileset."
            );
            continue;
        }

        PlacedChunk pc;
        pc.id      = *finalChunkId;
        pc.gridX   = gx;
        pc.gridY   = gy;
        pc.biomeId = biomeId;

        const int placedTilesetId = ChunkRegistry::GetTemplate(pc.id).tilesetId;

        if (!lockedTilesetId.has_value())
        {
            lockedTilesetId = placedTilesetId;

            if (usedFallback)
            {
                LogDebug(
                    "Adjusted level tileset to fallback chunk tilesetId=" +
                    std::to_string(*lockedTilesetId)
                );
            }
            else
            {
                LogDebug(
                    "Locked level tileset to first placed chunk tilesetId=" +
                    std::to_string(*lockedTilesetId)
                );
            }
        }

        m_layout.push_back(pc);
        placedCount++;
        biomeUsage[biomeId]++;

        if (usedFallback)
            fallbackUsed++;
    }

    if (lockedTilesetId.has_value())
    {
        AssertPlacedChunksShareTileset(*lockedTilesetId);
    }

    LogDebug(
        "Chunk selection complete: " +
        std::to_string(placedCount) + " placed, " +
        std::to_string(fallbackUsed) + " fallback chunks used."
    );

    for (const auto& entry : biomeUsage)
    {
        LogDebug(
            "  BiomeId " + std::to_string(entry.first) +
            " -> " + std::to_string(entry.second) + " chunks"
        );
    }

    if (m_layout.empty())
    {
        LogDebug("WARNING: No chunks were selected; level will be empty.");
    }
}

// ============================================================================
// Stage 3: Layout chunks in a grid
// ============================================================================
void LevelGenerator::LayoutChunks()
{
    // Layout is already assigned during SelectChunks().
    LogDebug("Layout complete: " + std::to_string(m_layout.size()) + " chunks placed.");
}

// ============================================================================
// Stage 4: Build tilemap from chunks
// ============================================================================
void LevelGenerator::BuildTilemapFromChunks()
{
    LogDebug("Building tilemap from chunks...");

    if (m_layout.empty())
    {
        LogDebug("No chunks placed; skipping tilemap build.");
        return;
    }

    const ChunkTemplate& firstTmpl = ChunkRegistry::GetTemplate(m_layout.front().id);
    const int requiredTilesetId    = firstTmpl.tilesetId;
    AssertPlacedChunksShareTileset(requiredTilesetId);

    m_tilemap.tilesetId = requiredTilesetId;

    // Initialize empty layers that match the number of layers in chunk templates.
    for (const auto& layer : firstTmpl.layers)
    {
        m_tilemap.AddLayer(layer.name);
    }

    for (const auto& pc : m_layout)
    {
        if (!IsChunkTilesetCompatible(pc, requiredTilesetId))
            continue;

        const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(pc.id);

        const int baseX = pc.gridX * m_chunkWidth;
        const int baseY = pc.gridY * m_chunkHeight;

        for (std::size_t layerIndex = 0; layerIndex < tmpl.layers.size(); ++layerIndex)
        {
            const auto& layer = tmpl.layers[layerIndex];

            for (int y = 0; y < m_chunkHeight; ++y)
            {
                if (y < 0 || y >= static_cast<int>(layer.tiles.size()))
                    continue;

                const auto& row = layer.tiles[y];

                for (int x = 0; x < m_chunkWidth; ++x)
                {
                    if (x < 0 || x >= static_cast<int>(row.size()))
                        continue;

                    const int tx = baseX + x;
                    const int ty = baseY + y;

                    if (!m_tilemap.IsInBounds(tx, ty))
                        continue;

                    const int tileId = row[x];
                    m_tilemap.SetTileID(static_cast<int>(layerIndex), tx, ty, tileId);
                }
            }
        }
    }

    LogDebug("Tilemap construction complete.");
}

// ============================================================================
// Stage 5: Generate spawns
// ============================================================================
void LevelGenerator::GenerateSpawns()
{
    LogDebug("Generating spawns...");

    const std::size_t groundLayerIndex = 0;

    // 1) Direct spawns from chunk templates
    for (const auto& pc : m_layout)
    {
        if (!IsChunkTilesetCompatible(pc, m_tilemap.tilesetId))
            continue;

        const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(pc.id);

        const int baseX = pc.gridX * m_chunkWidth;
        const int baseY = pc.gridY * m_chunkHeight;

        for (const auto& ds : tmpl.directSpawns)
        {
            Game::SpawnRequest req;
            req.entityId = ds.entityId;
            req.level    = ds.entityId % 100;
            req.gridX    = baseX + ds.x;
            req.gridY    = baseY + ds.y;
            req.source   = Game::SpawnSource::Direct;

            m_spawns.push_back(req);
        }

        // 2) Biome-driven random spawns for this chunk's area
        for (int localY = 0; localY < tmpl.height; ++localY)
        {
            for (int localX = 0; localX < tmpl.width; ++localX)
            {
                const int worldX = baseX + localX;
                const int worldY = baseY + localY;

                if (!m_tilemap.IsInBounds(worldX, worldY))
                    continue;

                const int tileId =
                    m_tilemap.GetTileID(groundLayerIndex, worldX, worldY);

                const TileMetadata* meta = TileMetadataRegistry::Get(tileId);
                if (!meta)
                    continue;

                if (meta->randomSpawnPool.empty())
                    continue;

                auto entityIdOpt =
                    BiomeSpawnRules::GetRandomEntityId(pc.biomeId,
                                                       meta->randomSpawnPool);
                if (!entityIdOpt.has_value())
                    continue;

                Game::SpawnRequest req;
                req.entityId = *entityIdOpt;
                req.level    = req.entityId % 100;
                req.gridX    = worldX;
                req.gridY    = worldY;
                req.source   = Game::SpawnSource::BiomePool;

                m_spawns.push_back(req);
            }
        }
    }

    LogDebug("Spawns generated: " + std::to_string(m_spawns.size()));
}

// ============================================================================
// Helpers
// ============================================================================
int LevelGenerator::GetChunksPerRow() const
{
    const int tilesPerLevelX = m_levelWidth / m_tileSize;
    return std::max(1, tilesPerLevelX / m_chunkWidth);
}

int LevelGenerator::GetChunkRows() const
{
    const int tilesPerLevelY = m_levelHeight / m_tileSize;
    return std::max(1, tilesPerLevelY / m_chunkHeight);
}

std::optional<ChunkRegistry::ChunkId>
LevelGenerator::SelectChunkIdForBiomeId(int biomeId,
                                        std::optional<int> requiredTilesetId)
{
    const std::vector<ChunkId> candidates =
        ChunkRegistry::GetChunksForBiomeId(biomeId);

    if (candidates.empty())
        return std::nullopt;

    std::vector<ChunkId> compatibleCandidates;
    compatibleCandidates.reserve(candidates.size());

    for (ChunkId id : candidates)
    {
        const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(id);

        if (!requiredTilesetId.has_value() || tmpl.tilesetId == *requiredTilesetId)
        {
            compatibleCandidates.push_back(id);
        }
    }

    if (compatibleCandidates.empty())
    {
        LogDebug(
            "WARNING: BiomeId " + std::to_string(biomeId) +
            " has no chunks compatible with locked tilesetId=" +
            (requiredTilesetId.has_value()
                 ? std::to_string(*requiredTilesetId)
                 : std::string("<none>")) +
            "."
        );
        return std::nullopt;
    }

    if (compatibleCandidates.size() == 1)
    {
        LogDebug(
            "WARNING: BiomeId " + std::to_string(biomeId) +
            " has only one tileset-compatible chunk template."
        );
    }

    std::uniform_int_distribution<std::size_t> dist(0, compatibleCandidates.size() - 1);
    return compatibleCandidates[dist(m_rng)];
}

std::optional<ChunkRegistry::ChunkId>
LevelGenerator::SelectCompatibleFallbackChunkId(std::optional<int> requiredTilesetId) const
{
    // Minimal, registry-driven fallback: use the canonical fallback ID,
    // and enforce tileset compatibility if a tileset is already locked.
    const ChunkId fallbackId = ChunkRegistry::FALLBACK_CHUNK_ID;

    if (!ChunkRegistry::HasChunk(fallbackId))
    {
        LogDebug("ERROR: FALLBACK_CHUNK_ID is not registered in ChunkRegistry.");
        return std::nullopt;
    }

    if (!requiredTilesetId.has_value())
    {
        return fallbackId;
    }

    const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(fallbackId);
    if (tmpl.tilesetId == *requiredTilesetId)
        return fallbackId;

    LogDebug(
        "WARNING: Fallback chunk tilesetId=" + std::to_string(tmpl.tilesetId) +
        " does not match locked tilesetId=" + std::to_string(*requiredTilesetId) + "."
    );

    return std::nullopt;
}

void LevelGenerator::AssertPlacedChunksShareTileset(int requiredTilesetId) const
{
#ifndef NDEBUG
    for (const auto& pc : m_layout)
    {
        const int chunkTilesetId = ChunkRegistry::GetTemplate(pc.id).tilesetId;

        if (chunkTilesetId != requiredTilesetId)
        {
            LogDebug(
                "ASSERTION FAILED: Chunk " + std::to_string(pc.id) +
                " uses tilesetId=" + std::to_string(chunkTilesetId) +
                " but expected level tilesetId=" + std::to_string(requiredTilesetId) + "."
            );

            assert(chunkTilesetId == requiredTilesetId &&
                   "LevelGenerator: all placed chunks must share the same tilesetId.");
        }
    }
#else
    (void)requiredTilesetId;
#endif
}

bool LevelGenerator::IsChunkTilesetCompatible(
    const LevelGenerator::PlacedChunk& pc,
    int requiredTilesetId) const
{
    const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(pc.id);

    if (tmpl.tilesetId == requiredTilesetId)
        return true;

    LogDebug(
        "WARNING: Chunk " + std::to_string(pc.id) +
        " uses tilesetId " + std::to_string(tmpl.tilesetId) +
        " but level tilesetId is " + std::to_string(requiredTilesetId) +
        ". Skipping this chunk to avoid mixed-tileset corruption."
    );

    return false;
}

void LevelGenerator::LogDebug(const std::string& msg) const
{
    if (!m_debug)
        return;

    std::cout << "[LevelGenerator] " << msg << std::endl;
}

} // namespace Game
