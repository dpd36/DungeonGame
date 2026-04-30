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

namespace Game
{
    namespace
    {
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
            for (const auto& s : chunk.directSpawns)
            {
                if (s.entityId == 1001000)
                    return true;
            }

            return false;
        }

        struct BranchPlacement
        {
            int logicalX = 0;
            int logicalY = 0;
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
        
        static void GetDirectionDelta(WorldDirection dir, int& outDx, int& outDy)
        {
            outDx = 0;
            outDy = 0;
        
            switch (dir)
            {
                case WorldDirection::Left:
                    outDx = -1;
                    break;
        
                case WorldDirection::Right:
                    outDx = 1;
                    break;
        
                case WorldDirection::Up:
                    outDy = -1;
                    break;
        
                case WorldDirection::Down:
                    outDy = 1;
                    break;
        
                default:
                    break;
            }
        }
        
        static bool IsLogicalSlotOccupied(const std::vector<BranchPlacement>& placements,
                                          int logicalX,
                                          int logicalY)
        {
            for (const auto& p : placements)
            {
                if (p.logicalX == logicalX && p.logicalY == logicalY)
                    return true;
            }
        
            return false;
        }
        
        static bool ConnectorsAlignForPlacement(const TransitionMarker& fromExit,
                                                const TransitionMarker& toEntrance,
                                                WorldDirection direction,
                                                int fromLogicalX,
                                                int fromLogicalY,
                                                int toLogicalX,
                                                int toLogicalY,
                                                int chunkTileWidth,
                                                int chunkTileHeight)
        {
            const int fromWorldTileX = fromLogicalX * chunkTileWidth + fromExit.x;
            const int fromWorldTileY = fromLogicalY * chunkTileHeight + fromExit.y;
        
            const int toWorldTileX = toLogicalX * chunkTileWidth + toEntrance.x;
            const int toWorldTileY = toLogicalY * chunkTileHeight + toEntrance.y;
        
            if (WorldDirectionFromString(fromExit.type) != direction)
                return false;
        
            if (WorldDirectionFromString(toEntrance.type) != OppositeDirection(direction))
                return false;
        
            if (direction == WorldDirection::Left ||
                direction == WorldDirection::Right)
            {
                return fromWorldTileY == toWorldTileY;
            }
        
            if (direction == WorldDirection::Up ||
                direction == WorldDirection::Down)
            {
                return fromWorldTileX == toWorldTileX;
            }
        
            return false;
        }
        
        static bool TryFindConnectorAwarePlacement(const std::vector<const ChunkTemplate*>& chunks,
                                                   const std::vector<BranchPlacement>& placements,
                                                   int chunkIndex,
                                                   int chunkTileWidth,
                                                   int chunkTileHeight,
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
        
            for (int parentIndex = 0; parentIndex < static_cast<int>(placements.size()); ++parentIndex)
            {
                const ChunkTemplate* parent = chunks[parentIndex];
                if (!parent)
                    continue;
        
                const BranchPlacement& parentPlacement = placements[parentIndex];
        
                for (WorldDirection direction : directionPriority)
                {
                    int dx = 0;
                    int dy = 0;
                    GetDirectionDelta(direction, dx, dy);
        
                    const int candidateLogicalX = parentPlacement.logicalX + dx;
                    const int candidateLogicalY = parentPlacement.logicalY + dy;
        
                    if (IsLogicalSlotOccupied(placements,
                                              candidateLogicalX,
                                              candidateLogicalY))
                    {
                        continue;
                    }
        
                    // -------------------------------------------------------------
                    // Case 1:
                    // parent exit -> candidate entrance
                    // -------------------------------------------------------------
                    for (const auto& parentExit : parent->exits)
                    {
                        for (const auto& candidateEntrance : candidate->entrances)
                        {
                            if (ConnectorsAlignForPlacement(parentExit,
                                                            candidateEntrance,
                                                            direction,
                                                            parentPlacement.logicalX,
                                                            parentPlacement.logicalY,
                                                            candidateLogicalX,
                                                            candidateLogicalY,
                                                            chunkTileWidth,
                                                            chunkTileHeight))
                            {
                                outPlacement.logicalX = candidateLogicalX;
                                outPlacement.logicalY = candidateLogicalY;
                                return true;
                            }
                        }
                    }
        
                    // -------------------------------------------------------------
                    // Case 2:
                    // candidate exit -> parent entrance
                    //
                    // This allows placement even when the authored one-way marker is
                    // expressed from the candidate back toward the already placed room.
                    // -------------------------------------------------------------
                    const WorldDirection candidateExitDirection =
                        OppositeDirection(direction);
        
                    for (const auto& candidateExit : candidate->exits)
                    {
                        for (const auto& parentEntrance : parent->entrances)
                        {
                            if (ConnectorsAlignForPlacement(candidateExit,
                                                            parentEntrance,
                                                            candidateExitDirection,
                                                            candidateLogicalX,
                                                            candidateLogicalY,
                                                            parentPlacement.logicalX,
                                                            parentPlacement.logicalY,
                                                            chunkTileWidth,
                                                            chunkTileHeight))
                            {
                                outPlacement.logicalX = candidateLogicalX;
                                outPlacement.logicalY = candidateLogicalY;
                                return true;
                            }
                        }
                    }
                }
            }
        
            return false;
        }

        static bool CanPlaceChunkIntoLayout(const std::vector<const ChunkTemplate*>& selectedChunks,
                                            int candidateIndex,
                                            int chunkTileWidth,
                                            int chunkTileHeight)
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
                                                    chunkTileWidth,
                                                    chunkTileHeight,
                                                    placement))
                {
                    return false;
                }

                testPlacements.push_back(placement);
            }

            return true;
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
        for (const auto& s : chunk.directSpawns)
        {
            SpawnRequest req;
            req.entityId = s.entityId;        // PMMMXX
            req.level    = s.entityId % 100;  // XX
            req.source   = SpawnSource::Direct;
            req.gridX    = s.x;
            req.gridY    = s.y;

            result.pendingSpawns.push_back(req);
        }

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

        for (const auto& s : chunk.directSpawns)
        {
            SpawnRequest req;
            req.entityId = s.entityId;
            req.level    = s.entityId % 100;
            req.source   = SpawnSource::Direct;
            req.gridX    = s.x;
            req.gridY    = s.y;
            result.pendingSpawns.push_back(req);
        }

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

            for (const auto& s : sourceChunk.directSpawns)
            {
                const bool isPlayerEntity = (s.entityId == 1001000);
                if (isPlayerEntity && chunkIndex != spawnChunkIndex)
                    continue;

                SpawnRequest req;
                req.entityId = s.entityId;
                req.level = s.entityId % 100;
                req.source = SpawnSource::Direct;
                req.gridX = s.x + (chunkIndex * chunkTileWidth);
                req.gridY = s.y;
                result.pendingSpawns.push_back(req);
            }
        }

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
    
        const int chunkTileWidth  = leadMap.GetWidth();
        const int chunkTileHeight = leadMap.GetHeight();
    
        const int chunkWidthPx  = chunkTileWidth * baseTileW;
        const int chunkHeightPx = chunkTileHeight * baseTileH;
    
        std::vector<BranchPlacement> logicalPlacements;
        logicalPlacements.reserve(chunks.size());
        
        // First chunk is always the deterministic root room.
        logicalPlacements.push_back({0, 0});
        
        for (int i = 1; i < static_cast<int>(chunks.size()); ++i)
        {
            BranchPlacement placement{};
        
            if (!TryFindConnectorAwarePlacement(chunks,
                                                logicalPlacements,
                                                i,
                                                chunkTileWidth,
                                                chunkTileHeight,
                                                placement))
            {
                Log::Error("GameLoader",
                           "BuildBranchingLayoutFromChunks: Could not place chunk index %d from compatible connectors.",
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }
        
            logicalPlacements.push_back(placement);
        }
        
        int minX = logicalPlacements[0].logicalX;
        int maxX = logicalPlacements[0].logicalX;
        int minY = logicalPlacements[0].logicalY;
        int maxY = logicalPlacements[0].logicalY;
        
        for (const auto& p : logicalPlacements)
        {
            minX = std::min(minX, p.logicalX);
            maxX = std::max(maxX, p.logicalX);
            minY = std::min(minY, p.logicalY);
            maxY = std::max(maxY, p.logicalY);
        }
    
        const int gridWidth  = maxX - minX + 1;
        const int gridHeight = maxY - minY + 1;
    
        WorldGrid grid;
        grid.Initialize(gridWidth, gridHeight, chunkWidthPx, chunkHeightPx);
    
        std::vector<WorldNode> placedNodes;
        placedNodes.reserve(chunks.size());
    
        for (int i = 0; i < static_cast<int>(chunks.size()); ++i)
        {
            const ChunkTemplate* c = chunks[i];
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
    
            const int thisChunkWidthPx  = map.GetWidth() * t.tileWidth;
            const int thisChunkHeightPx = map.GetHeight() * t.tileHeight;
    
            if (thisChunkWidthPx != chunkWidthPx ||
                thisChunkHeightPx != chunkHeightPx)
            {
                Log::Error("GameLoader",
                           "BuildBranchingLayoutFromChunks: Chunk size mismatch at index %d.",
                           i);
                return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
            }
    
            const BranchPlacement logical = logicalPlacements[i];
    
            const int gridX = logical.logicalX - minX;
            const int gridY = logical.logicalY - minY;
    
            const int worldTileX = gridX * chunkTileWidth;
            const int worldTileY = gridY * chunkTileHeight;
    
            WorldNode node = WorldNode::FromChunkTemplate(
                i + 1,
                *c,
                worldTileX,
                worldTileY
            );
    
            placedNodes.push_back(node);
    
            grid.SetChunk(gridX, gridY, std::move(map));
        }
    
        LoadedGame result(std::move(leadMap), std::move(grid));
        result.globalBackdropId = GetGlobalBackdropIdForBiome(biomeId);
    
        if (!result.roomGraph.BuildGraphFromPlacedNodes(placedNodes))
        {
            Log::Error("GameLoader",
                       "BuildBranchingLayoutFromChunks: Failed to build RoomGraph.");
        }
    
        for (int chunkIndex = 0; chunkIndex < static_cast<int>(chunks.size()); ++chunkIndex)
        {
            const ChunkTemplate& sourceChunk = *chunks[chunkIndex];
    
            const BranchPlacement logical = logicalPlacements[chunkIndex];
    
            const int gridX = logical.logicalX - minX;
            const int gridY = logical.logicalY - minY;
    
            const int spawnOffsetX = gridX * chunkTileWidth;
            const int spawnOffsetY = gridY * chunkTileHeight;
    
            for (const auto& s : sourceChunk.directSpawns)
            {
                const bool isPlayerEntity = (s.entityId == 1001000);
                if (isPlayerEntity && chunkIndex != spawnChunkIndex)
                    continue;
    
                SpawnRequest req;
                req.entityId = s.entityId;
                req.level = s.entityId % 100;
                req.source = SpawnSource::Direct;
                req.gridX = s.x + spawnOffsetX;
                req.gridY = s.y + spawnOffsetY;
    
                result.pendingSpawns.push_back(req);
            }
        }
    
        return result;
    }

    LoadedGame GameLoader::BuildProceduralWorldFromRegistry(int biomeId,
                                                            int roomCount,
                                                            unsigned int seed,
                                                            int spawnChunkIndex)
    {
        if (roomCount <= 0)
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: roomCount must be greater than 0.");
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        std::vector<const ChunkTemplate*> candidates;

        const auto allChunks = ChunkRegistry::GetAll();

        for (const ChunkTemplate* chunk : allChunks)
        {
            if (!chunk)
                continue;

            if (chunk->biomeId != biomeId)
                continue;

            candidates.push_back(chunk);
        }

        if (candidates.empty())
        {
            Log::Error("GameLoader",
                    "BuildProceduralWorldFromRegistry: No chunks found for biomeId %d.",
                    biomeId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        std::mt19937 rng(seed);

        std::vector<const ChunkTemplate*> startCandidates;
        std::vector<const ChunkTemplate*> normalCandidates;
        
        for (const ChunkTemplate* chunk : candidates)
        {
            if (!chunk)
                continue;
        
            if (HasPlayerSpawn(*chunk))
                startCandidates.push_back(chunk);
            else
                normalCandidates.push_back(chunk);
        }
        
        if (startCandidates.empty())
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: No player-start chunk found for biomeId %d.",
                       biomeId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }
        
        std::shuffle(startCandidates.begin(), startCandidates.end(), rng);
        std::shuffle(normalCandidates.begin(), normalCandidates.end(), rng);
        
        // -------------------------------------------------------------------------
        // Use the selected start chunk as the root. The root defines the tile size
        // and chunk dimensions required for placement validation.
        // -------------------------------------------------------------------------
        const ChunkTemplate* startChunk = startCandidates.front();
        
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
        // Try candidates until we either reach roomCount or run out.
        // A candidate is accepted only if the current selected layout can place it.
        // -------------------------------------------------------------------------
        for (const ChunkTemplate* candidate : normalCandidates)
        {
            if (static_cast<int>(selectedChunks.size()) >= roomCount)
                break;
        
            if (!candidate)
                continue;
        
            if (candidate->width != chunkTileWidth ||
                candidate->height != chunkTileHeight)
            {
                Log::Warning("GameLoader",
                             "BuildProceduralWorldFromRegistry: Rejected chunk %d due to size mismatch.",
                             candidate->id);
                continue;
            }
        
            selectedChunks.push_back(candidate);
        
            const int candidateIndex =
                static_cast<int>(selectedChunks.size()) - 1;
        
            if (!CanPlaceChunkIntoLayout(selectedChunks,
                                         candidateIndex,
                                         chunkTileWidth,
                                         chunkTileHeight))
            {
                Log::Warning("GameLoader",
                             "BuildProceduralWorldFromRegistry: Rejected chunk %d because it could not be placed by connectors.",
                             candidate->id);
        
                selectedChunks.pop_back();
                continue;
            }
        
            Log::Info("GameLoader",
                      "BuildProceduralWorldFromRegistry: Accepted chunk %d as room %d.",
                      candidate->id,
                      static_cast<int>(selectedChunks.size()));
        }
        
        if (static_cast<int>(selectedChunks.size()) < roomCount)
        {
            Log::Error("GameLoader",
                       "BuildProceduralWorldFromRegistry: Requested %d rooms but only placed %d valid rooms.",
                       roomCount,
                       static_cast<int>(selectedChunks.size()));
        
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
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