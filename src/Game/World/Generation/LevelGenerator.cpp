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
        // m_selectedChunks.clear();
        m_layout.clear();

        InitializeSeed(seed);
        SelectChunks();
        LayoutChunks();
        BuildTilemapFromChunks();
        GenerateSpawns();

        // Build the output object using the generated data.
        // No single biome is stored here because biome now belongs to each chunk.
        GeneratedLevel out(m_levelWidth, m_levelHeight, m_tileSize);
        out.tilemap = std::move(m_tilemap);
        out.spawns  = std::move(m_spawns);
        out.seed    = m_seed;
        //out.biome   = biome;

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
    // Stage 2: Chunk selection (by biome)
    // ============================================================================
    void LevelGenerator::SelectChunks()
    {
       LogDebug("Selecting chunks using deterministic per-chunk biome assignment...");

        const int chunksPerRow = GetChunksPerRow();
        const int rows = GetChunkRows();
        const int totalChunks = chunksPerRow * rows;

    m_layout.clear();
    m_layout.reserve(static_cast<std::size_t>(totalChunks));

    int placedCount = 0;
    int fallbackUsed = 0;
    std::unordered_map<std::string, int> biomeUsage;

    for (int i = 0; i < totalChunks; ++i)
    {
        const int gx = i % chunksPerRow;
        const int gy = i / chunksPerRow;

        const std::string biome =
            BiomeSelector::GetBiomeForChunk(gx, gy, m_seed);
        // Assign biome before choosing a chunk so biome-specific pools are used correctly.

        const auto selectedId = SelectChunkIdForBiome(biome);
        if (!selectedId.has_value())
        {
            LogDebug("WARNING: Biome '" + biome +
                     "' has no chunk templates. Using fallback chunk at (" +
                     std::to_string(gx) + "," + std::to_string(gy) + ").");

            PlacedChunk fallbackChunk;
            fallbackChunk.id = ChunkRegistry::FALLBACK_CHUNK_ID;
            fallbackChunk.gridX = gx;
            fallbackChunk.gridY = gy;
            fallbackChunk.biome = biome;

            m_layout.push_back(fallbackChunk);
            placedCount++;
            fallbackUsed++;
            biomeUsage[biome]++;
            continue;
        }

            PlacedChunk pc;
            pc.id = *selectedId;
            pc.gridX = gx;
            pc.gridY = gy;
            pc.biome = assignedBiome;
            // Keeps biome attached to the placed chunk so later spawn logic stays data-driven.

            m_layout.push_back(pc);

            LogDebug("Chunk (" + std::to_string(gx) + "," + std::to_string(gy) +
                     ") assigned biome: " + assignedBiome +
                     " | selected chunk id: " + std::to_string(pc.id));
        }

        if (m_layout.empty())
        {
            LogDebug("No chunks were selected; level will be empty.");
            return;
        }


        LogDebug("Selected " + std::to_string(m_layout.size()) + " chunks.");
    }
    

    // ============================================================================
    // Stage 3: Layout chunks in a grid
    // ============================================================================
    void LevelGenerator::LayoutChunks()
    {
        LogDebug("Laying out chunks...");

        /*
        m_layout.clear();

        int chunksPerRow = GetChunksPerRow();
        for (size_t i = 0; i < m_selectedChunks.size(); ++i)
        {
            int gx = static_cast<int>(i % chunksPerRow);
            int gy = static_cast<int>(i / chunksPerRow);

            PlacedChunk pc;
            pc.id    = m_selectedChunks[i];
            pc.gridX = gx;
            pc.gridY = gy;

            m_layout.push_back(pc);
        }
        // Chunks already have gridX/gridY from SelectChunks().
        // This stage remains so the pipeline stays easy to read and extend later.
*/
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

// Initialize empty layers that match the number of layers in chunk templates.
// We DO NOT copy template dimensions → prevents size mismatch crash.
        
       
        const ChunkTemplate& firstTmpl = ChunkRegistry::GetTemplate(m_layout.front().id);
        const int requiredTilesetId = firstTmpl.tilesetId;
        m_tilemap.tilesetId = firstTmpl.tilesetId;
    // Copies the tileset ID from the first selected chunk into the generated tilemap.
    // This keeps collision and rendering systems able to look up valid tileset metadata.
        for (const auto& layer : firstTmpl.layers)
    {
        m_tilemap.AddLayer(layer.name);
        // Creates empty level-sized layers → safe for stitching chunks
    }

        

        for (const auto& pc : m_layout)
        {
             if (!IsChunkTilesetCompatible(pc, requiredTilesetId))
            continue;
        // Skips chunks that would corrupt the level by mixing tilesets.

            const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(pc.id);

            int baseX = pc.gridX * m_chunkWidth;
            int baseY = pc.gridY * m_chunkHeight;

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
             continue;
            // Keeps spawn generation aligned with the chunks that were actually allowed into the tilemap.
            const ChunkTemplate& tmpl = ChunkRegistry::GetTemplate(pc.id);

            const int baseX = pc.gridX * m_chunkWidth;
            const int baseY = pc.gridY * m_chunkHeight;

            for (const auto& ds : tmpl.directSpawns)
            {
                Game::SpawnRequest req;
                req.entityId = ds.entityId;
                req.level    = ds.entityId % 100; // if you want level auto‑derived
                req.gridX    = baseX + ds.x;
                req.gridY    = baseY + ds.y;
                req.source   = Game::SpawnSource::Direct;

                m_spawns.push_back(req);
            }
        

            // --------------------------------------------------------------------
            // 2) Biome-driven random spawns for just this chunk's area
            // --------------------------------------------------------------------
            // We use pc.biome here instead of a global biome.
            // That makes spawning follow the actual biome assigned to this chunk.
        for (int localY = 0; localY < tmpl.height; ++localY)
            {
                for (int localX = 0; localX < tmpl.width; ++localX)
                {
                    const int worldX = baseX + localX;
                    const int worldY = baseY + localY;

                    if (!m_tilemap.IsInBounds(worldX, worldY))
                        continue;

                    const int tileId = m_tilemap.GetTileID(groundLayerIndex, worldX, worldY);

                    const TileMetadata* meta = TileMetadataRegistry::Get(tileId);
                    if (!meta)
                        continue;

                    if (meta->randomSpawnPool.empty())
                        continue;

                    auto entityIdOpt = BiomeSpawnRules::GetRandomEntityId(pc.biome, meta->randomSpawnPool);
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
    LevelGenerator::SelectChunkIdForBiome(const std::string& biome)
    {
        const std::vector<ChunkId> candidates = ChunkRegistry::GetChunksForBiome(biome);
        if (candidates.empty())
            return std::nullopt;

        std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
        return candidates[dist(m_rng)];
        // Isolates biome-pool selection in one helper so SelectChunks stays simple and easier to extend.
       // int tilesPerChunkX = m_chunkWidth;
        //int tilesPerLevelX = m_levelWidth / m_tileSize;
        //return std::max(1, tilesPerLevelX / tilesPerChunkX);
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