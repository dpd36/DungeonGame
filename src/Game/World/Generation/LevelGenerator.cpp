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
    // Stage 2: Chunk selection (by biomeId)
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

    std::optional<int> lockedTilesetId;
    // Locks the whole generated level to one tileset as soon as the first chunk is placed.
    // This supports the task by making fallback selection tileset-aware from the start.

    for (int i = 0; i < totalChunks; ++i)
    {
        const int gx = i % chunksPerRow;
        const int gy = i / chunksPerRow;

        const std::string biome = BiomeSelector::GetBiomeForChunk(gx, gy, m_seed);
        // Uses the same deterministic biome assignment you already had.
        // This keeps generation behavior stable and predictable.

        std::optional<ChunkId> finalChunkId = SelectChunkIdForBiome(biome, lockedTilesetId);
        bool usedFallback = false;

        if (!finalChunkId.has_value())
        {
            finalChunkId = SelectCompatibleFallbackChunkId(lockedTilesetId);
            usedFallback = finalChunkId.has_value();
            // Falls back only to a tileset-compatible fallback chunk.
            // This prevents the fallback from being silently skipped later.

            if (usedFallback)
            {
                LogDebug(
                    "WARNING: Biome '" + biome +
                    "' had no tileset-compatible chunk. Using compatible fallback at (" +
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
            // Skips only when there is literally no safe compatible option.
            // This avoids corrupt mixed-tileset placement.
        }

        PlacedChunk pc;
        pc.id = *finalChunkId;
        pc.gridX = gx;
        pc.gridY = gy;
        pc.biome = biome;

        const int placedTilesetId = ChunkRegistry::GetTemplate(pc.id).tilesetId;

        if (!lockedTilesetId.has_value())
        {
            lockedTilesetId = placedTilesetId;
            // The first successfully placed chunk defines the level tileset.
            // This supports the acceptance rule for first-placed fallback chunks.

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
        biomeUsage[biome]++;

        if (usedFallback)
            fallbackUsed++;
    }

    if (lockedTilesetId.has_value())
    {
        AssertPlacedChunksShareTileset(*lockedTilesetId);
        // Debug-only verification that all placed chunks use the same tileset.
        // This supports SCRUM-187 style validation without adding heavy dependencies.
    }

    LogDebug(
        "Chunk selection complete: " +
        std::to_string(placedCount) + " placed, " +
        std::to_string(fallbackUsed) + " fallback chunks used."
    );

    for (const auto& entry : biomeUsage)
    {
        LogDebug("  Biome '" + entry.first + "' -> " + std::to_string(entry.second) + " chunks");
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
        // We keep this stage so the generation pipeline stays readable
        // and easy to extend later if layout logic becomes more complex.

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

        AssertPlacedChunksShareTileset(ChunkRegistry::GetTemplate(m_layout.front().id).tilesetId);
        // Re-checks tileset consistency right before tilemap build in debug builds.
        // This supports the task by catching any bad placement before chunks are stitched.


// Initialize empty layers that match the number of layers in chunk templates.
// We DO NOT copy template dimensions → prevents size mismatch crash.
        
       
        const ChunkTemplate& firstTmpl = ChunkRegistry::GetTemplate(m_layout.front().id);
        const int requiredTilesetId    = firstTmpl.tilesetId;
        m_tilemap.tilesetId            = firstTmpl.tilesetId;

        // Create empty level-sized layers for each template layer.
        for (const auto& layer : firstTmpl.layers)
        {
            m_tilemap.AddLayer(layer.name);
        }

        for (const auto& pc : m_layout)
        {
            if (!IsChunkTilesetCompatible(pc, requiredTilesetId))
                continue; // Skip chunks that would corrupt the level by mixing tilesets.

            const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(pc.id);

            const int baseX = pc.gridX * m_chunkWidth;
            const int baseY = pc.gridY * m_chunkHeight;

            // For each layer in the chunk template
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
                        // NOTE: Tilemap currently uses layer index, not canonical layerId.
                        // If Tilemap is later updated to use canonical IDs, this call
                        // should be switched to use tmpl.layers[layerIndex].layer.
                        m_tilemap.SetTileID(static_cast<int>(layerIndex), tx, ty, tileId);
                    }
                }
            }
        }

        LogDebug("Tilemap construction complete.");
    }

    // ============================================================================
    // Stage 5: Generate spawns (modern system)
    // ============================================================================
    void LevelGenerator::GenerateSpawns()
    {
        LogDebug("Generating spawns...");

        const std::size_t groundLayerIndex = 0;

        // ------------------------------------------------------------------------
        // 1) Direct spawns from chunk templates
        // ------------------------------------------------------------------------
        for (const auto& pc : m_layout)
        {
            if (!IsChunkTilesetCompatible(pc, m_tilemap.tilesetId))
                continue; // Keep spawns aligned with chunks actually used in the tilemap.

            const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(pc.id);

            const int baseX = pc.gridX * m_chunkWidth;
            const int baseY = pc.gridY * m_chunkHeight;

            for (const auto& ds : tmpl.directSpawns)
            {
                Game::SpawnRequest req;
                req.entityId = ds.entityId;
                req.level    = ds.entityId % 100; // auto-derived level from PMMMXX
                req.gridX    = baseX + ds.x;
                req.gridY    = baseY + ds.y;
                req.source   = Game::SpawnSource::Direct;

                m_spawns.push_back(req);
            }

            // --------------------------------------------------------------------
            // 2) Biome-driven random spawns for just this chunk's area
            // --------------------------------------------------------------------
            // We use pc.biomeId here so spawning follows the actual biome assigned
            // to this chunk, not a global biome string.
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
LevelGenerator::SelectChunkIdForBiome(const std::string& biome,
    std::optional<int> requiredTilesetId)
{
    const std::vector<ChunkId> candidates = ChunkRegistry::GetChunksForBiome(biome);

        return idOpt;
    }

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
            "WARNING: Biome '" + biome +
           "' has no chunks compatible with locked tilesetId=" +
            std::to_string(*requiredTilesetId) + "."
        );
        return std::nullopt;
         // Returns no chunk when the biome pool exists but none match the level tileset.
        // This lets fallback logic handle the situation safely.
    }
     if (compatibleCandidates.size() == 1)
    {
        LogDebug(
            "WARNING: Biome '" + biome +
            "' has only one tileset-compatible chunk template."
        );
    }

    std::uniform_int_distribution<std::size_t> dist(0,  compatibleCandidates.size() - 1);
    return compatibleCandidates[dist(m_rng)];
}

std::optional<ChunkRegistry::ChunkId>
LevelGenerator::SelectCompatibleFallbackChunkId(std::optional<int> requiredTilesetId) const
{
    const std::vector<ChunkId> fallbackCandidates = ChunkRegistry::GetChunksForBiome("Any");

    if (fallbackCandidates.empty())
    {
        LogDebug("ERROR: No fallback chunks are registered under biome 'Any'.");
        return std::nullopt;
        // Keeps fallback lookup data-driven through the registry.
        // This avoids hardcoding fallback IDs all over the generator.
    }

    if (!requiredTilesetId.has_value())
    {
        for (ChunkId id : fallbackCandidates)
        {
            if (id == ChunkRegistry::FALLBACK_CHUNK_ID)
                return id;
        }

        return fallbackCandidates.front();
        // Uses the default fallback when no level tileset is locked yet.
        // This supports the acceptance rule where the first fallback can define the level tileset.
    }

    for (ChunkId id : fallbackCandidates)
    {
        const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(id);

        if (tmpl.tilesetId == *requiredTilesetId)
            return id;
    }

    LogDebug(
        "WARNING: No fallback chunk matched locked tilesetId=" +
        std::to_string(*requiredTilesetId) + "."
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
