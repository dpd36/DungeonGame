/**
 * ============================================================================
 * @file GameLoader.cpp
 * @brief Runtime constructor for static maps and chunk‑based worlds.
 *
 * OVERVIEW
 * --------
 * GameLoader performs ZERO file I/O and ZERO path resolution.
 *
 * SystemLoader is the ONLY subsystem that:
 *   • Loads JSON files
 *   • Resolves project-relative paths to absolute paths
 *   • Loads tilesets, textures, and metadata
 *   • Constructs ChunkTemplate objects
 *
 * GameLoader consumes fully-loaded ChunkTemplate objects and produces:
 *   • Tilemap
 *   • WorldGrid
 *   • TilemapCollision oracle
 *   • Direct and biome-based spawn requests
 *
 * GameLoader must NEVER:
 *   • Read files
 *   • Write files
 *   • Resolve paths
 *   • Call GetProjectPath()
 *   • Perform any I/O
 * ============================================================================
 */

#include "GameLoader.h"
#include "Game/World/ChunkTemplate.h"
#include "Game/System/BiomeSpawnRules.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/Physics/TilemapCollision.h"
#include "Game/World/ChunkRegistry.h"

#include <algorithm>
#include <random>
#include <unordered_map>
#include <unordered_set>

namespace Game
{
    namespace
    {
        constexpr int kPlayerEntityId = 1001000;

        static int GetGlobalBackdropIdForBiome(int biomeId)
        {
            switch (biomeId)
            {
                case 1:  return 101001; // Dungeon
                case 2:  return 102001; // Forest
                case 3:  return 103001; // Desert
                case 4:  return 104001; // Cave
                default: return 100001; // Fallback
            }
        }

        static bool HasPlayerSpawn(const ChunkTemplate& chunk)
        {
            if (!chunk.playerSpawnPoints.empty())
                return true;

            for (const auto& s : chunk.directSpawns)
            {
                if (s.entityId == kPlayerEntityId)
                    return true;
            }

            return false;
        }

        static bool HasAnyConnector(const ChunkTemplate& chunk)
        {
            return !chunk.entrances.empty() || !chunk.exits.empty();
        }

        static bool HasEntranceAndExit(const ChunkTemplate& chunk)
        {
            return !chunk.entrances.empty() && !chunk.exits.empty();
        }

        static bool IsRuntimeChunkId(int chunkId)
        {
            // Runtime chunks use PBBDDD numeric IDs.
            // 900000+ is the chunk namespace.
            return chunkId >= 900000;
        }

        static bool IsValidProceduralStartChunk(const ChunkTemplate& chunk,
                                                int biomeId)
        {
            if (!IsRuntimeChunkId(chunk.id))
                return false;

            if (chunk.biomeId != biomeId)
                return false;

            if (!HasPlayerSpawn(chunk))
                return false;

            // Start room needs a way out.
            if (chunk.exits.empty())
                return false;

            return true;
        }

        static bool IsValidProceduralNormalChunk(const ChunkTemplate& chunk,
                                                int biomeId)
        {
            if (!IsRuntimeChunkId(chunk.id))
                return false;

            if (chunk.biomeId != biomeId)
                return false;

            // Normal rooms need both sides of graph participation.
            if (!HasEntranceAndExit(chunk))
                return false;

            return true;
        }

        static int PickWeightedBiomeId(
            const std::unordered_map<int, std::vector<const ChunkTemplate*>>& chunksByBiome,
            const std::unordered_map<int, int>& biomeWeights,
            std::mt19937& rng)
        {
            int totalWeight = 0;
            std::vector<std::pair<int, int>> weightedBiomes;
            weightedBiomes.reserve(chunksByBiome.size());

            for (const auto& [biomeId, chunks] : chunksByBiome)
            {
                if (chunks.empty())
                    continue;

                const auto it = biomeWeights.find(biomeId);
                const int weight = (it != biomeWeights.end()) ? std::max(0, it->second) : 1;
                if (weight <= 0)
                    continue;

                weightedBiomes.push_back({ biomeId, weight });
                totalWeight += weight;
            }

            if (weightedBiomes.empty())
            {
                for (const auto& [biomeId, chunks] : chunksByBiome)
                {
                    if (!chunks.empty())
                        weightedBiomes.push_back({ biomeId, 1 });
                }
                totalWeight = static_cast<int>(weightedBiomes.size());
            }

            if (weightedBiomes.empty() || totalWeight <= 0)
                return 0;

            std::uniform_int_distribution<int> dist(1, totalWeight);
            int roll = dist(rng);
            for (const auto& [biomeId, weight] : weightedBiomes)
            {
                roll -= weight;
                if (roll <= 0)
                    return biomeId;
            }

            return weightedBiomes.back().first;
        }

        struct BranchPlacement
        {
            int worldTileX = 0;
            int worldTileY = 0;
        };
        
        static WorldDirection OppositeDirection(WorldDirection dir)
        {
            switch (dir)
            {
                case WorldDirection::Left:  return WorldDirection::Right;
                case WorldDirection::Right: return WorldDirection::Left;
                case WorldDirection::Up:    return WorldDirection::Down;
                case WorldDirection::Down:  return WorldDirection::Up;
                default:                    return WorldDirection::None;
            }
        }

        static bool BoundsOverlap(int ax, int ay, int aw, int ah,
                                  int bx, int by, int bw, int bh)
        {
            return ax < bx + bw &&
            ax + aw > bx &&
            ay < by + bh &&
            ay + ah > by;
        }

        static bool PlacementOverlapsExisting(
                                            const std::vector<const ChunkTemplate*>& chunks,
                                            const std::vector<BranchPlacement>& placements,
                                            int candidateWorldTileX,
                                            int candidateWorldTileY,
                                            int candidateWidth,
                                            int candidateHeight)
        {
            for (int i = 0; i < static_cast<int>(placements.size()); ++i)
            {
                const ChunkTemplate* existing = chunks[i];
                if (!existing)
                    continue;

                const auto& p = placements[i];

                if (BoundsOverlap(candidateWorldTileX,
                                    candidateWorldTileY,
                                    candidateWidth,
                                    candidateHeight,
                                    p.worldTileX,
                                    p.worldTileY,
                                    existing->width,
                                    existing->height))
                {
                    return true;
                }
            }

            return false;
        }

        static bool TryComputeConnectorPlacement(
        const ChunkTemplate& parent,
        const BranchPlacement& parentPlacement,
        const TransitionMarker& parentMarker,
        const ChunkTemplate& candidate,
        const TransitionMarker& candidateMarker,
        WorldDirection candidateRelativeDirection,
        BranchPlacement& outPlacement)
        {
        if (WorldDirectionFromString(parentMarker.type) != candidateRelativeDirection)
        return false;

        if (WorldDirectionFromString(candidateMarker.type) !=
        OppositeDirection(candidateRelativeDirection))
        {
        return false;
        }

        switch (candidateRelativeDirection)
        {
        case WorldDirection::Right:
        outPlacement.worldTileX = parentPlacement.worldTileX + parent.width;
        outPlacement.worldTileY =
        parentPlacement.worldTileY + parentMarker.y - candidateMarker.y;
        return true;

        case WorldDirection::Left:
        outPlacement.worldTileX = parentPlacement.worldTileX - candidate.width;
        outPlacement.worldTileY =
        parentPlacement.worldTileY + parentMarker.y - candidateMarker.y;
        return true;

        case WorldDirection::Down:
        outPlacement.worldTileX =
        parentPlacement.worldTileX + parentMarker.x - candidateMarker.x;
        outPlacement.worldTileY = parentPlacement.worldTileY + parent.height;
        return true;

        case WorldDirection::Up:
        outPlacement.worldTileX =
        parentPlacement.worldTileX + parentMarker.x - candidateMarker.x;
        outPlacement.worldTileY = parentPlacement.worldTileY - candidate.height;
        return true;

        default:
        return false;
        }
        }
        
        static bool TryFindConnectorAwarePlacement(
            const std::vector<const ChunkTemplate*>& chunks,
            const std::vector<BranchPlacement>& placements,
            int chunkIndex,
            BranchPlacement& outPlacement)
        {
            const ChunkTemplate* candidate = chunks[chunkIndex];
            if (!candidate)
                return false;
        
            const WorldDirection directionPriority[] =
            {
                WorldDirection::Right,
                WorldDirection::Down,
                WorldDirection::Up,
                WorldDirection::Left
            };
        
            for (int parentIndex = 0;
                 parentIndex < static_cast<int>(placements.size());
                 ++parentIndex)
            {
                const ChunkTemplate* parent = chunks[parentIndex];
                if (!parent)
                    continue;
        
                const BranchPlacement& parentPlacement = placements[parentIndex];
        
                for (WorldDirection direction : directionPriority)
                {
                    BranchPlacement placement{};
        
                    // Parent exit -> candidate entrance
                    for (const auto& parentExit : parent->exits)
                    {
                        for (const auto& candidateEntrance : candidate->entrances)
                        {
                            if (!TryComputeConnectorPlacement(*parent,
                                                              parentPlacement,
                                                              parentExit,
                                                              *candidate,
                                                              candidateEntrance,
                                                              direction,
                                                              placement))
                            {
                                continue;
                            }
        
                            if (PlacementOverlapsExisting(chunks,
                                                          placements,
                                                          placement.worldTileX,
                                                          placement.worldTileY,
                                                          candidate->width,
                                                          candidate->height))
                            {
                                continue;
                            }
        
                            outPlacement = placement;
                            return true;
                        }
                    }
        
                    // Candidate exit -> parent entrance
                    for (const auto& parentEntrance : parent->entrances)
                    {
                        for (const auto& candidateExit : candidate->exits)
                        {
                            if (!TryComputeConnectorPlacement(*parent,
                                                              parentPlacement,
                                                              parentEntrance,
                                                              *candidate,
                                                              candidateExit,
                                                              direction,
                                                              placement))
                            {
                                continue;
                            }
        
                            if (PlacementOverlapsExisting(chunks,
                                                          placements,
                                                          placement.worldTileX,
                                                          placement.worldTileY,
                                                          candidate->width,
                                                          candidate->height))
                            {
                                continue;
                            }
        
                            outPlacement = placement;
                            return true;
                        }
                    }
                }
            }
        
            return false;
        }

        static bool CanPlaceChunkIntoLayout(
            const std::vector<const ChunkTemplate*>& selectedChunks,
            int candidateIndex)
        {
            std::vector<BranchPlacement> testPlacements;
            testPlacements.reserve(selectedChunks.size());
        
            testPlacements.push_back({0, 0});
        
            for (int i = 1; i <= candidateIndex; ++i)
            {
                BranchPlacement placement{};
        
                if (!TryFindConnectorAwarePlacement(selectedChunks,
                                                    testPlacements,
                                                    i,
                                                    placement))
                {
                    return false;
                }
        
                testPlacements.push_back(placement);
            }
        
            return true;
        }

        static bool TryGetPlayerSpawnTile(const ChunkTemplate& chunk,
                                          int& outTileX,
                                          int& outTileY)
        {
            if (!chunk.playerSpawnPoints.empty())
            {
                outTileX = chunk.playerSpawnPoints.front().x;
                outTileY = chunk.playerSpawnPoints.front().y;
                return true;
            }

            for (const auto& s : chunk.directSpawns)
            {
                if (s.entityId != kPlayerEntityId)
                    continue;

                outTileX = s.x;
                outTileY = s.y;
                return true;
            }

            return false;
        }

        static void AppendMonsterDirectSpawns(const ChunkTemplate& chunk,
                                              int tileOffsetX,
                                              int tileOffsetY,
                                              std::vector<SpawnRequest>& outSpawns)
        {
            for (const auto& s : chunk.directSpawns)
            {
                if (s.entityId == kPlayerEntityId)
                    continue;

                SpawnRequest req;
                req.entityId = s.entityId;
                req.level = s.entityId % 100;
                req.source = SpawnSource::Direct;
                req.gridX = s.x + tileOffsetX;
                req.gridY = s.y + tileOffsetY;
                outSpawns.push_back(req);
            }
        }

        static void AppendPlayerStartSpawn(const ChunkTemplate& chunk,
                                           int tileOffsetX,
                                           int tileOffsetY,
                                           std::vector<SpawnRequest>& outSpawns)
        {
            int localSpawnX = 0;
            int localSpawnY = 0;
            if (!TryGetPlayerSpawnTile(chunk, localSpawnX, localSpawnY))
            {
                Log::Error("GameLoader",
                           "Missing player start in chunk %d. Add playerSpawnPoints or a direct player spawn.",
                           chunk.id);
                return;
            }

            SpawnRequest req;
            req.entityId = kPlayerEntityId;
            req.level = kPlayerEntityId % 100;
            req.source = SpawnSource::Direct;
            req.gridX = localSpawnX + tileOffsetX;
            req.gridY = localSpawnY + tileOffsetY;
            outSpawns.push_back(req);
        }
    }

    // ============================================================================
    // BuildFromChunk — the ONLY entry point for constructing a static map
    // ============================================================================
    LoadedGame GameLoader::BuildFromChunk(const ChunkTemplate& chunk)
    {
        const int biomeId = chunk.biomeId;

        // ----------------------------------------------------------------------
        // 1. Retrieve tileset metadata (ID-based)
        // ----------------------------------------------------------------------
        const int tilesetId = chunk.tilesetId;

        if (!TilesetRegistry::Has(tilesetId))
        {
            Log::Error("GameLoader",
                    "BuildFromChunk: Missing tileset metadata for ID %d.",
                    tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const Tileset& tileset = TilesetRegistry::GetMetadata(tilesetId);

        if (!tileset.IsValid())
        {
            Log::Error("GameLoader",
                    "BuildFromChunk: Invalid tileset metadata for ID %d.",
                    tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const int tileW = tileset.tileWidth;
        const int tileH = tileset.tileHeight;

        // ----------------------------------------------------------------------
        // 2. Build Tilemap
        // ----------------------------------------------------------------------
        Tilemap map = chunk.BuildTilemap(tileW, tileH);
        map.tilesetId = tilesetId;

        // ----------------------------------------------------------------------
        // 3. Initialize WorldGrid (single-chunk world)
        // ----------------------------------------------------------------------
        const int chunkWidthPx  = map.GetWidth()  * tileW;
        const int chunkHeightPx = map.GetHeight() * tileH;

        WorldGrid grid;
        grid.Initialize(1, 1, chunkWidthPx, chunkHeightPx);

        {
            Tilemap copy = map;
            grid.SetChunk(0, 0, std::move(copy));
        }

        // ----------------------------------------------------------------------
        // 4. Construct LoadedGame
        // ----------------------------------------------------------------------
        LoadedGame result(std::move(map), std::move(grid));
        result.globalBackdropId = GetGlobalBackdropIdForBiome(biomeId);

        // ----------------------------------------------------------------------
        // 5. Build TilemapCollision oracle - moved to GameControlLoop::Init
        // ----------------------------------------------------------------------
        // result.collisionOracle =
        //     std::make_unique<TilemapCollision>(&result.worldGrid);

        // ----------------------------------------------------------------------
        // 6. Direct spawns (explicit PMMMXX)
        // ----------------------------------------------------------------------
        AppendMonsterDirectSpawns(chunk, 0, 0, result.pendingSpawns);
        AppendPlayerStartSpawn(chunk, 0, 0, result.pendingSpawns);

        // ----------------------------------------------------------------------
        // 7. Biome-based random spawns (PMMMXX)
        // ----------------------------------------------------------------------
        const int width  = result.tilemap.GetWidth();
        const int height = result.tilemap.GetHeight();

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                int tileId = result.tilemap.GetTileID(0, x, y);

                // Direct metadata lookup
                const TileMetadata& meta = tileset.GetMetadata(tileId);

                if (meta.randomSpawnPool.empty())
                    continue;

                const std::string& poolTag = meta.randomSpawnPool;

                auto idOpt = BiomeSpawnRules::GetRandomEntityId(biomeId, poolTag);
                if (!idOpt)
                    continue;

                int entityId = *idOpt; // PMMMXX

                SpawnRequest req;
                req.entityId = entityId;
                req.level    = entityId % 100; // XX
                req.source   = SpawnSource::BiomePool;
                req.gridX    = x;
                req.gridY    = y;

                result.pendingSpawns.push_back(req);
            }
        }

        return result;
    }

    LoadedGame GameLoader::BuildHorizontalPairFromChunk(const ChunkTemplate& chunk)
    {
        const int biomeId = chunk.biomeId;
        const int tilesetId = chunk.tilesetId;

        if (!TilesetRegistry::Has(tilesetId))
        {
            Log::Error("GameLoader",
                       "BuildHorizontalPairFromChunk: Missing tileset metadata for ID %d.",
                       tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const Tileset& tileset = TilesetRegistry::GetMetadata(tilesetId);
        if (!tileset.IsValid())
        {
            Log::Error("GameLoader",
                       "BuildHorizontalPairFromChunk: Invalid tileset metadata for ID %d.",
                       tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const int tileW = tileset.tileWidth;
        const int tileH = tileset.tileHeight;

        Tilemap leftMap = chunk.BuildTilemap(tileW, tileH);
        leftMap.tilesetId = tilesetId;

        const int chunkWidthPx  = leftMap.GetWidth() * tileW;
        const int chunkHeightPx = leftMap.GetHeight() * tileH;

        WorldGrid grid;
        grid.Initialize(2, 1, chunkWidthPx, chunkHeightPx);

        {
            Tilemap leftCopy = leftMap;
            grid.SetChunk(0, 0, std::move(leftCopy));

            Tilemap rightCopy = leftMap;
            grid.SetChunk(1, 0, std::move(rightCopy));
        }

        LoadedGame result(std::move(leftMap), std::move(grid));
        result.globalBackdropId = GetGlobalBackdropIdForBiome(biomeId);

        AppendMonsterDirectSpawns(chunk, 0, 0, result.pendingSpawns);
        AppendPlayerStartSpawn(chunk, 0, 0, result.pendingSpawns);

        return result;
    }

    LoadedGame GameLoader::BuildHorizontalChainFromChunks(const std::vector<const ChunkTemplate*>& chunks,
                                                          int spawnChunkIndex)
    {
        if (chunks.empty() || !chunks[0])
        {
            Log::Error("GameLoader",
                       "BuildHorizontalChainFromChunks: Empty chunk chain.");
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const ChunkTemplate& firstChunk = *chunks[0];
        const int biomeId = firstChunk.biomeId;

        if (spawnChunkIndex < 0 ||
            spawnChunkIndex >= static_cast<int>(chunks.size()) ||
            !chunks[spawnChunkIndex])
        {
            spawnChunkIndex = 0;
        }

        if (!TilesetRegistry::Has(firstChunk.tilesetId))
        {
            Log::Error("GameLoader",
                       "BuildHorizontalChainFromChunks: Missing tileset metadata for ID %d.",
                       firstChunk.tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const Tileset& firstTileset = TilesetRegistry::GetMetadata(firstChunk.tilesetId);
        if (!firstTileset.IsValid())
        {
            Log::Error("GameLoader",
                       "BuildHorizontalChainFromChunks: Invalid tileset metadata for ID %d.",
                       firstChunk.tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const int baseTileW = firstTileset.tileWidth;
        const int baseTileH = firstTileset.tileHeight;
        Tilemap leadMap = firstChunk.BuildTilemap(baseTileW, baseTileH);
        leadMap.tilesetId = firstChunk.tilesetId;

        const int chunkWidthPx = leadMap.GetWidth() * baseTileW;
        const int chunkHeightPx = leadMap.GetHeight() * baseTileH;

        WorldGrid grid;
        grid.Initialize(static_cast<int>(chunks.size()), 1, chunkWidthPx, chunkHeightPx);

        for (int i = 0; i < static_cast<int>(chunks.size()); ++i)
        {
            const ChunkTemplate* c = chunks[i];
            if (!c)
            {
                Log::Error("GameLoader",
                           "BuildHorizontalChainFromChunks: Null chunk at index %d.",
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }

            if (!TilesetRegistry::Has(c->tilesetId))
            {
                Log::Error("GameLoader",
                           "BuildHorizontalChainFromChunks: Missing tileset metadata for ID %d (index %d).",
                           c->tilesetId,
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }

            const Tileset& t = TilesetRegistry::GetMetadata(c->tilesetId);
            if (!t.IsValid())
            {
                Log::Error("GameLoader",
                           "BuildHorizontalChainFromChunks: Invalid tileset metadata for ID %d (index %d).",
                           c->tilesetId,
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }

            Tilemap map = c->BuildTilemap(t.tileWidth, t.tileHeight);
            map.tilesetId = c->tilesetId;

            const int thisChunkWidthPx = map.GetWidth() * t.tileWidth;
            const int thisChunkHeightPx = map.GetHeight() * t.tileHeight;

            if (thisChunkWidthPx != chunkWidthPx || thisChunkHeightPx != chunkHeightPx)
            {
                Log::Error("GameLoader",
                           "BuildHorizontalChainFromChunks: Chunk size mismatch at index %d.",
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }

            grid.SetChunk(i, 0, std::move(map));
        }

        LoadedGame result(std::move(leadMap), std::move(grid));
        result.globalBackdropId = GetGlobalBackdropIdForBiome(biomeId);
        
        if (!result.roomGraph.BuildHorizontalChainFromChunks(chunks))
        {
            Log::Error("GameLoader",
                       "BuildHorizontalChainFromChunks: Failed to build RoomGraph.");
        }
        
        const int chunkTileWidth = leadMap.GetWidth();

        // Spawn authored entities for every chunk in the chain, but keep the
        // player spawn bound to the selected chunk index.
        for (int chunkIndex = 0; chunkIndex < static_cast<int>(chunks.size()); ++chunkIndex)
        {
            const ChunkTemplate& sourceChunk = *chunks[chunkIndex];

            AppendMonsterDirectSpawns(sourceChunk,
                                      chunkIndex * chunkTileWidth,
                                      0,
                                      result.pendingSpawns);
        }

        AppendPlayerStartSpawn(*chunks[spawnChunkIndex],
                               spawnChunkIndex * chunkTileWidth,
                               0,
                               result.pendingSpawns);

        return result;
    }
        LoadedGame GameLoader::LoadNewGame(const NewGameOptions& opts)
    {
        // Receives fully validated options from SystemLoader/UI.
        // Future generation tasks can use opts.biomes, opts.worldSize,
        // opts.difficulty, opts.playerType, and opts.seed here.
        Log::Info("GameLoader",
                  "LoadNewGame: worldSize=%s difficulty=%s playerType=%s seed=%d biomeCount=%zu",
                  opts.worldSize.c_str(),
                  opts.difficulty.c_str(),
                  opts.playerType.c_str(),
                  opts.seed,
                  opts.biomes.size());

        // Temporary safe fallback:
        // keep existing world-loading behavior until procedural generation
        // is wired directly to NewGameOptions.
        return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
    }

    LoadedGame GameLoader::BuildBranchingLayoutFromChunks(
        const std::vector<const ChunkTemplate*>& chunks,
        int spawnChunkIndex)
    {
        if (chunks.empty() || !chunks[0])
        {
            Log::Error("GameLoader",
                       "BuildBranchingLayoutFromChunks: Empty chunk list.");
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }
    
        const ChunkTemplate& firstChunk = *chunks[0];
        const int biomeId = firstChunk.biomeId;
    
        if (spawnChunkIndex < 0 ||
            spawnChunkIndex >= static_cast<int>(chunks.size()) ||
            !chunks[spawnChunkIndex])
        {
            spawnChunkIndex = 0;
        }
    
        if (!TilesetRegistry::Has(firstChunk.tilesetId))
        {
            Log::Error("GameLoader",
                       "BuildBranchingLayoutFromChunks: Missing tileset metadata for ID %d.",
                       firstChunk.tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }
    
        const Tileset& firstTileset = TilesetRegistry::GetMetadata(firstChunk.tilesetId);
        if (!firstTileset.IsValid())
        {
            Log::Error("GameLoader",
                       "BuildBranchingLayoutFromChunks: Invalid tileset metadata for ID %d.",
                       firstChunk.tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }
    
        const int baseTileW = firstTileset.tileWidth;
        const int baseTileH = firstTileset.tileHeight;
    
        Tilemap leadMap = firstChunk.BuildTilemap(baseTileW, baseTileH);
        leadMap.tilesetId = firstChunk.tilesetId;
    
        const int rootChunkTileWidth  = leadMap.GetWidth();
        const int rootChunkTileHeight = leadMap.GetHeight();
    
        std::vector<BranchPlacement> logicalPlacements;
        logicalPlacements.reserve(chunks.size());
        
        // placedChunks mirrors logicalPlacements — only successfully placed entries
        std::vector<const ChunkTemplate*> placedChunks;
        placedChunks.reserve(chunks.size());

        // First chunk is always the deterministic root room.
        logicalPlacements.push_back({0, 0});
        placedChunks.push_back(chunks[0]);
        
        for (int i = 1; i < static_cast<int>(chunks.size()); ++i)
        {
            // Temporarily append so TryFindConnectorAwarePlacement can see the candidate
            placedChunks.push_back(chunks[i]);
            const int candidateIndex = static_cast<int>(placedChunks.size()) - 1;

            BranchPlacement placement{};
            if (!TryFindConnectorAwarePlacement(placedChunks,
                                                logicalPlacements,
                                                candidateIndex,
                                                placement))
            {
                Log::Warning("GameLoader",
                           "BuildBranchingLayoutFromChunks: Could not place chunk index %d — skipping.",
                           i);
                placedChunks.pop_back();
                continue;
            }
        
            logicalPlacements.push_back(placement);
            // placedChunks[candidateIndex] already appended above — keep it
        }
        
        // Normalize room graph coordinates so no room starts at negative world space.
        // Connector placement may grow left/up from the root; WorldGrid collision
        // queries currently expect non-negative world coordinates.
        int minWorldTileX = logicalPlacements[0].worldTileX;
        int minWorldTileY = logicalPlacements[0].worldTileY;
        
        for (const auto& placement : logicalPlacements)
        {
            minWorldTileX = std::min(minWorldTileX, placement.worldTileX);
            minWorldTileY = std::min(minWorldTileY, placement.worldTileY);
        }
        
        if (minWorldTileX < 0 || minWorldTileY < 0)
        {
            for (auto& placement : logicalPlacements)
            {
                placement.worldTileX -= minWorldTileX;
                placement.worldTileY -= minWorldTileY;
            }
        
            Log::Info("GameLoader",
                      "BuildBranchingLayoutFromChunks: Normalized room coordinates by (%d, %d).",
                      -minWorldTileX,
                      -minWorldTileY);
        }
        
        WorldGrid grid;
        grid.InitializePlaced();
    
        std::vector<WorldNode> placedNodes;
        placedNodes.reserve(placedChunks.size());
    
        for (int i = 0; i < static_cast<int>(placedChunks.size()); ++i)
        {
            const ChunkTemplate* c = placedChunks[i];
            if (!c)
            {
                Log::Error("GameLoader",
                           "BuildBranchingLayoutFromChunks: Null chunk at index %d.",
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }
    
            if (!TilesetRegistry::Has(c->tilesetId))
            {
                Log::Error("GameLoader",
                           "BuildBranchingLayoutFromChunks: Missing tileset metadata for ID %d (index %d).",
                           c->tilesetId,
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }
    
            const Tileset& t = TilesetRegistry::GetMetadata(c->tilesetId);
            if (!t.IsValid())
            {
                Log::Error("GameLoader",
                           "BuildBranchingLayoutFromChunks: Invalid tileset metadata for ID %d (index %d).",
                           c->tilesetId,
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }
    
            Tilemap map = c->BuildTilemap(t.tileWidth, t.tileHeight);
            map.tilesetId = c->tilesetId;
    
            const BranchPlacement placement = logicalPlacements[i];

            const int worldTileX = placement.worldTileX;
            const int worldTileY = placement.worldTileY;

            Log::Info("GameLoader",
                    "BuildBranchingLayoutFromChunks: Room %d chunk %d placed at worldTile=(%d, %d), size=%dx%d.",
                    i + 1,
                    c->id,
                    worldTileX,
                    worldTileY,
                    c->width,
                    c->height);
    
            WorldNode node = WorldNode::FromChunkTemplate(
                i + 1,
                *c,
                worldTileX,
                worldTileY
            );
    
            placedNodes.push_back(node);
    
            grid.AddPlacedChunk(
                std::move(map),
                worldTileX * t.tileWidth,
                worldTileY * t.tileHeight
            );
        }
    
        LoadedGame result(std::move(leadMap), std::move(grid));
        result.globalBackdropId = GetGlobalBackdropIdForBiome(biomeId);
    
        if (!result.roomGraph.BuildGraphFromPlacedNodes(placedNodes))
        {
            Log::Error("GameLoader",
                       "BuildBranchingLayoutFromChunks: Failed to build RoomGraph.");
        }
    
        for (int chunkIndex = 0; chunkIndex < static_cast<int>(placedChunks.size()); ++chunkIndex)
        {
            const ChunkTemplate& sourceChunk = *placedChunks[chunkIndex];
    
            const BranchPlacement placement = logicalPlacements[chunkIndex];

            const int spawnOffsetX = placement.worldTileX;
            const int spawnOffsetY = placement.worldTileY;
    
            AppendMonsterDirectSpawns(sourceChunk,
                                      spawnOffsetX,
                                      spawnOffsetY,
                                      result.pendingSpawns);
        }

        const BranchPlacement spawnPlacement = logicalPlacements[spawnChunkIndex];
        AppendPlayerStartSpawn(*placedChunks[spawnChunkIndex],
                               spawnPlacement.worldTileX,
                               spawnPlacement.worldTileY,
                               result.pendingSpawns);
    
        return result;
    }

    LoadedGame GameLoader::BuildProceduralWorldFromRegistry(int biomeId,
                                                            int roomCount,
                                                            unsigned int seed,
                                                            int spawnChunkIndex)
    {
        return BuildProceduralWorldFromRegistry(
            std::vector<int>{ biomeId },
            roomCount,
            seed,
            spawnChunkIndex,
            {}
        );
    }

    LoadedGame GameLoader::BuildProceduralWorldFromRegistry(const std::vector<int>& biomeIds,
                                                            int roomCount,
                                                            unsigned int seed,
                                                            int spawnChunkIndex)
    {
        return BuildProceduralWorldFromRegistry(
            biomeIds,
            roomCount,
            seed,
            spawnChunkIndex,
            {}
        );
    }

    LoadedGame GameLoader::BuildProceduralWorldFromRegistry(
                                                            const std::vector<int>& biomeIds,
                                                            int roomCount,
                                                            unsigned int seed,
                                                            int spawnChunkIndex,
                                                            const std::unordered_map<int, int>& biomeWeights)
    {
        if (roomCount <= 0)
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: roomCount must be greater than 0.");
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        std::vector<int> effectiveBiomeIds = biomeIds;
        effectiveBiomeIds.erase(
            std::remove_if(
                effectiveBiomeIds.begin(),
                effectiveBiomeIds.end(),
                [](int biomeId) { return biomeId <= 0; }
            ),
            effectiveBiomeIds.end()
        );

        if (effectiveBiomeIds.empty())
            effectiveBiomeIds.push_back(1);

        if (std::find(effectiveBiomeIds.begin(), effectiveBiomeIds.end(), 1) == effectiveBiomeIds.end())
            effectiveBiomeIds.push_back(1);

        std::unordered_set<int> allowedBiomes(
            effectiveBiomeIds.begin(),
            effectiveBiomeIds.end()
        );

        std::vector<const ChunkTemplate*> candidates;

        const auto allChunks = ChunkRegistry::GetAll();
        
        for (const ChunkTemplate* chunk : allChunks)
        {
            if (!chunk)
                continue;

            Log::Info("GameLoader",
                "Candidate scan: chunk=%d biome=%d entrances=%d exits=%d hasPlayer=%d",
                chunk->id,
                chunk->biomeId,
                static_cast<int>(chunk->entrances.size()),
                static_cast<int>(chunk->exits.size()),
                HasPlayerSpawn(*chunk) ? 1 : 0);
        
            if (!IsRuntimeChunkId(chunk->id))
            {
                Log::Warning("GameLoader",
                             "BuildProceduralWorldFromRegistry: Skipping non-runtime chunk id %d.",
                             chunk->id);
                continue;
            }

            if (allowedBiomes.find(chunk->biomeId) == allowedBiomes.end())
                continue;
        
            if (!HasAnyConnector(*chunk))
            {
                Log::Warning("GameLoader",
                             "BuildProceduralWorldFromRegistry: Skipping chunk %d because it has no entrances or exits.",
                             chunk->id);
                continue;
            }
        
            candidates.push_back(chunk);
        }
        
        if (candidates.empty())
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: No valid procedural chunks found for selected biome set.");
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        std::mt19937 rng(seed);

        std::vector<const ChunkTemplate*> startCandidates;
        std::unordered_map<int, std::vector<const ChunkTemplate*>> normalCandidatesByBiome;
        std::vector<const ChunkTemplate*> bossCandidates;
        constexpr int kRequiredStartBiomeId = 1; // Dungeon start is mandatory.

        auto HasTag = [](const ChunkTemplate* c, const std::string& tag) {
            return std::find(c->tags.begin(), c->tags.end(), tag) != c->tags.end();
        };
        
        for (const ChunkTemplate* chunk : candidates)
        {
            if (!chunk)
                continue;

            // Boss-tagged rooms are placed last, not in the normal pool
            if (HasTag(chunk, "boss"))
            {
                bossCandidates.push_back(chunk);
                continue;
            }

            if (chunk->biomeId == kRequiredStartBiomeId &&
                IsValidProceduralStartChunk(*chunk, kRequiredStartBiomeId))
            {
                startCandidates.push_back(chunk);
                continue;
            }

            if (IsValidProceduralNormalChunk(*chunk, chunk->biomeId))
            {
                normalCandidatesByBiome[chunk->biomeId].push_back(chunk);
                continue;
            }
        
            Log::Warning("GameLoader",
                         "BuildProceduralWorldFromRegistry: Rejected chunk %d because it does not meet procedural connector requirements.",
                         chunk->id);
        }
        
        if (startCandidates.empty())
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: No Dungeon player-start chunk found.");
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        std::size_t normalCandidateCount = 0;
        for (const auto& [_, pool] : normalCandidatesByBiome)
            normalCandidateCount += pool.size();

        if (roomCount > 1 && normalCandidateCount == 0)
        {
            Log::Error("GameLoader",
                    "BuildProceduralWorldFromRegistry: No valid normal connector chunks found for selected biome set.");
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }
        
        std::shuffle(startCandidates.begin(), startCandidates.end(), rng);
        for (auto& [_, pool] : normalCandidatesByBiome)
            std::shuffle(pool.begin(), pool.end(), rng);
        
        // -------------------------------------------------------------------------
        // Use the selected start chunk as the root. The root defines the tile size
        // and chunk dimensions required for placement validation.
        // -------------------------------------------------------------------------
        const ChunkTemplate* startChunk = startCandidates.front();

        // Start-capable chunks that were not chosen as the root can still be used as
        // normal rooms. BuildBranchingLayoutFromChunks only spawns from spawnChunkIndex,
        // so extra player spawns in non-root chunk templates will not create duplicates.
        for (const ChunkTemplate* startCandidate : startCandidates)
        {
            if (!startCandidate || startCandidate == startChunk)
                continue;

            if (HasEntranceAndExit(*startCandidate))
                normalCandidatesByBiome[startCandidate->biomeId].push_back(startCandidate);
        }

        Log::Info("GameLoader",
                  "BuildProceduralWorldFromRegistry: startCandidates=%d normalCandidates=%d.",
                  static_cast<int>(startCandidates.size()),
                  static_cast<int>(normalCandidateCount));
  
        for (const ChunkTemplate* c : startCandidates)
        {
            if (c)
                Log::Info("GameLoader", "  start candidate: %d", c->id);
        }
        
        for (const auto& [biomeId, candidatesForBiome] : normalCandidatesByBiome)
        {
            for (const ChunkTemplate* c : candidatesForBiome)
            {
                if (c)
                    Log::Info("GameLoader", "  normal candidate: chunk=%d biome=%d", c->id, biomeId);
            }
        }
        
        if (!TilesetRegistry::Has(startChunk->tilesetId))
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: Start chunk %d has missing tileset ID %d.",
                       startChunk->id,
                       startChunk->tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }
        
        const Tileset& startTileset = TilesetRegistry::GetMetadata(startChunk->tilesetId);
        if (!startTileset.IsValid())
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: Start chunk %d has invalid tileset ID %d.",
                       startChunk->id,
                       startChunk->tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }
        
        const int chunkTileWidth = startChunk->width;
        const int chunkTileHeight = startChunk->height;
        
        std::vector<const ChunkTemplate*> selectedChunks;
        selectedChunks.reserve(roomCount);
        selectedChunks.push_back(startChunk);
        
        Log::Info("GameLoader",
                  "BuildProceduralWorldFromRegistry: Selected start chunk %d.",
                  startChunk->id);
        
        // -------------------------------------------------------------------------
        // Biome-run selection: pick a biome, fill 5-10 rooms from it, then switch.
        // This creates sequential biome blocks rather than random per-room draws.
        // Chunks may be reused if the pool is exhausted (after all used once).
        // -------------------------------------------------------------------------
        int stalledIterations = 0;
        const int stallLimit = std::max(32, roomCount * 12);

        // Snapshot original pools for reuse when a pool is depleted
        std::unordered_map<int, std::vector<const ChunkTemplate*>> originalPoolsByBiome = normalCandidatesByBiome;

        int currentBiome = -1;
        int biomeRunRemaining = 0;

        while (static_cast<int>(selectedChunks.size()) < roomCount)
        {
            // Start a new biome run if needed
            if (biomeRunRemaining <= 0)
            {
                currentBiome = PickWeightedBiomeId(normalCandidatesByBiome, biomeWeights, rng);
                if (currentBiome <= 0)
                    break;
                // Cap run to pool size so we don't exhaust-and-refill in a tight loop
                const int poolSize = [&]() {
                    auto it = normalCandidatesByBiome.find(currentBiome);
                    if (it != normalCandidatesByBiome.end()) return static_cast<int>(it->second.size());
                    auto oit = originalPoolsByBiome.find(currentBiome);
                    return (oit != originalPoolsByBiome.end()) ? static_cast<int>(oit->second.size()) : 1;
                }();
                std::uniform_int_distribution<int> runDist(2, 5);
                biomeRunRemaining = std::min(runDist(rng), std::max(1, poolSize));
            }

            auto poolIt = normalCandidatesByBiome.find(currentBiome);
            if (poolIt == normalCandidatesByBiome.end() || poolIt->second.empty())
            {
                // Refill from original pool before giving up on this biome
                auto origIt = originalPoolsByBiome.find(currentBiome);
                if (origIt != originalPoolsByBiome.end() && !origIt->second.empty())
                {
                    normalCandidatesByBiome[currentBiome] = origIt->second;
                    std::shuffle(normalCandidatesByBiome[currentBiome].begin(),
                                 normalCandidatesByBiome[currentBiome].end(), rng);
                    poolIt = normalCandidatesByBiome.find(currentBiome);
                }
                else
                {
                    biomeRunRemaining = 0; // switch biome next iteration
                    ++stalledIterations;
                    if (stalledIterations > stallLimit)
                        break;
                    continue;
                }
            }

            bool accepted = false;
            auto& pool = poolIt->second;
            while (!pool.empty())
            {
                const ChunkTemplate* candidate = pool.back();
                pool.pop_back();

                if (!candidate)
                    continue;

                Log::Info("GameLoader",
                          "BuildProceduralWorldFromRegistry: Trying candidate chunk %d from biome %d.",
                          candidate->id,
                          currentBiome);

                selectedChunks.push_back(candidate);

                const int candidateIndex = static_cast<int>(selectedChunks.size()) - 1;
                if (!CanPlaceChunkIntoLayout(selectedChunks, candidateIndex))
                {
                    Log::Warning("GameLoader",
                                 "BuildProceduralWorldFromRegistry: Rejected chunk %d because it could not be placed by connectors.",
                                 candidate->id);
                    selectedChunks.pop_back();
                    continue;
                }

                accepted = true;
                --biomeRunRemaining;
                stalledIterations = 0;

                Log::Info("GameLoader",
                          "BuildProceduralWorldFromRegistry: Accepted chunk %d as room %d.",
                          candidate->id,
                          static_cast<int>(selectedChunks.size()));
                break;
            }

            if (!accepted)
            {
                biomeRunRemaining = 0; // try a different biome
                ++stalledIterations;
                if (stalledIterations > stallLimit)
                    break;
            }
        }

        // -------------------------------------------------------------------------
        // Append boss room last (exactly once if available)
        // -------------------------------------------------------------------------
        if (!bossCandidates.empty())
        {
            std::shuffle(bossCandidates.begin(), bossCandidates.end(), rng);
            for (const ChunkTemplate* bossChunk : bossCandidates)
            {
                if (!bossChunk)
                    continue;
                selectedChunks.push_back(bossChunk);
                const int bossIndex = static_cast<int>(selectedChunks.size()) - 1;
                if (!CanPlaceChunkIntoLayout(selectedChunks, bossIndex))
                {
                    Log::Warning("GameLoader",
                                 "BuildProceduralWorldFromRegistry: Could not place boss chunk %d.",
                                 bossChunk->id);
                    selectedChunks.pop_back();
                }
                else
                {
                    Log::Info("GameLoader",
                              "BuildProceduralWorldFromRegistry: Placed boss room %d as final room.",
                              bossChunk->id);
                    break; // only one boss room
                }
            }
        }

        
        if (static_cast<int>(selectedChunks.size()) < roomCount)
        {
            Log::Warning("GameLoader",
                         "BuildProceduralWorldFromRegistry: Requested %d rooms but only placed %d valid rooms. Building partial world for debugging.",
                         roomCount,
                         static_cast<int>(selectedChunks.size()));
        }
        
        Log::Info("GameLoader",
                  "BuildProceduralWorldFromRegistry: Final procedural room count = %d.",
                  static_cast<int>(selectedChunks.size()));
        
        for (int i = 0; i < static_cast<int>(selectedChunks.size()); ++i)
        {
            Log::Info("GameLoader",
                      "BuildProceduralWorldFromRegistry: Room %d uses chunk %d.",
                      i + 1,
                      selectedChunks[i]->id);
        }
        
        // Player spawn is guaranteed in chunk index 0.
        return BuildBranchingLayoutFromChunks(selectedChunks, 0);
    }

} // namespace Game