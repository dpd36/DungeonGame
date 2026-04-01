/**
 * LevelGenerator.cpp
 * ------------------
 * Implements the modular pipeline level generator.
 *
 * SCRUM‑135 Update Notes
 * ----------------------
 * • Removed obsolete TILE_ENTRANCE / TILE_EXIT constants.
 * • Updated validation and BFS to use TileType enum from TileType.h.
 * • Updated Tilemap construction to use (width, height, tileWidth, tileHeight).
 * • Preserved all diagnostic comments and debug logs (including Eil’s).
 */

#include "Game/World/Generation/Levelgenerator.h"
#include "Game/World/TileType.h"
#include "Game/World/Generation/PlayabilityValidatorSimple.h" // Adds lightweight validation system
#include "Engine/Resources/DifficultyConfigLoader.h"
#include "Engine/Resources/ChunkTemplateLoader.h"

#include <iostream>
#include <ctime>
#include <algorithm>
#include <queue>
#include <stdexcept>

// ========== CONSTRUCTOR ==========

LevelGenerator::LevelGenerator(int levelWidth, int levelHeight, 
                               int chunkW, int chunkH, int tileSz)
    : targetWidth(levelWidth)
    , targetHeight(levelHeight)
    , chunkWidth(chunkW)
    , chunkHeight(chunkH)
    , tileSize(tileSz)
    , context(levelWidth, levelHeight, chunkW, chunkH, tileSz)
{
    if (levelWidth <= 0 || levelHeight <= 0)
        throw std::invalid_argument("Level dimensions must be positive");
    
    if (chunkW <= 0 || chunkH <= 0)
        throw std::invalid_argument("Chunk dimensions must be positive");
    
    if (tileSz <= 0)
        throw std::invalid_argument("Tile size must be positive");
    
    if (levelWidth % chunkWidth != 0 || levelHeight % chunkHeight != 0)
    {
        LogDebug("Warning: Level dimensions not multiple of chunk dimensions. "
                 "Last chunk will be partial.");
    }
    // Load available chunk templates once so the generator can make
    // difficulty-aware selections using real template metadata.
    LoadChunkTemplatesFromDirectory("Assets/Chunks");
}

// ========== PUBLIC API ==========

LevelData LevelGenerator::GenerateLevel(std::optional<int> seed)
{
    try {
        LogDebug("=== Starting Level Generation Pipeline ===");
        
        InitializeSeed(seed);
        SelectChunks();

        if (context.selectedChunkTemplates.empty())
            throw std::runtime_error("No chunks selected for generation");
        
        GenerateChunks();
        StitchChunks();
        
        std::unique_ptr<Tilemap> finalMap = BuildTilemapFromChunks();
        
        // Place a basic entrance and exit so the default validator is not
        // guaranteed to fail for reasons unrelated to Task 3.
        PlaceDefaultEntranceAndExit(*finalMap);

        // Ensure there is always at least one valid path
        ForceSimplePath(*finalMap);
      // CHANGE #16: Do NOT overwrite entrance/exit tiles
        PlaceDefaultEntranceAndExit(*finalMap);


int attempts = 0;
const int MAX_ATTEMPTS = 5;

do
{
        ValidatePlayability(*finalMap);
        if (context.playable)
        break;

    attempts++;
    LogDebug("Validation failed → regenerating attempt " + std::to_string(attempts));

    GenerateChunks();
    StitchChunks();
    finalMap = BuildTilemapFromChunks();
    PlaceDefaultEntranceAndExit(*finalMap);
    ForceSimplePath(*finalMap);
    } while (attempts < MAX_ATTEMPTS);
// Ensures generator retries instead of returning broken levels → improves reliability without infinite loops    


        LevelData result(targetWidth, targetHeight, tileSize, context.seed);
        result.tilemap = std::move(finalMap);
        result.isValid = context.playable;
        
        LogDebug("=== Generation Complete (Valid: " + std::string(result.isValid ? "Yes" : "No") + ") ===");
        
        return result;
    }
    catch (const std::exception& e) {
        LogDebug(std::string("Generation failed: ") + e.what());
        LevelData result(targetWidth, targetHeight, tileSize, context.seed);
        result.isValid = false;
        result.warnings.push_back(e.what());
        return result;
    }
}

// Loads difficulty config from JSON so the generator behavior changes at runtime
// instead of relying on hard-coded difficulty values.
bool LevelGenerator::LoadDifficultyConfig(const std::string& path)
{
    DifficultyConfigLoader loader;
    auto loaded = loader.LoadFromFile(path);

    if (!loaded.has_value())
    {
        LogDebug("Difficulty config load failed. Generator will use default behavior.");
        hasDifficultyConfig = false;
        return false;
    }

    difficultyConfig = loaded.value();
    difficultyConfig.Clamp();
    hasDifficultyConfig = true;

    LogDebug("Difficulty config loaded successfully");
    LogDebug("  platformDensity=" + std::to_string(difficultyConfig.platformDensity));
    LogDebug("  gapFrequency=" + std::to_string(difficultyConfig.gapFrequency));
    LogDebug("  verticalVariation=" + std::to_string(difficultyConfig.verticalVariation));
    LogDebug("  hazardFrequency=" + std::to_string(difficultyConfig.hazardFrequency));
    LogDebug("  minChunkDifficulty=" + std::to_string(difficultyConfig.minChunkDifficulty));
    LogDebug("  maxChunkDifficulty=" + std::to_string(difficultyConfig.maxChunkDifficulty));

    return true;
}

// Loads chunk templates once and stores them for weighted difficulty-based
// selection during Stage 2.
void LevelGenerator::LoadChunkTemplatesFromDirectory(const std::string& directory)
{
    loadedChunkTemplates.clear();
    templateIndexById.clear();

    try
    {
        loadedChunkTemplates = ChunkTemplateLoader::LoadAllFromDirectory(directory);

        for (size_t i = 0; i < loadedChunkTemplates.size(); ++i)
        {
            templateIndexById[loadedChunkTemplates[i].id] = i;
        }

        LogDebug("Loaded " + std::to_string(loadedChunkTemplates.size()) +
                 " chunk templates from " + directory);
    }
    catch (const std::exception& e)
    {
        LogDebug(std::string("Failed to load chunk templates: ") + e.what());
    }
}
// Produces a simple weight for a chunk template based on how well it matches
// the active difficulty configuration.
float LevelGenerator::ScoreChunkTemplate(const ChunkTemplate& chunk, float targetDifficulty) const
{
    // Convert chunk difficulty from 1..5 into 0..1 so it can be compared
    // directly with config-driven target difficulty values.
    float normalizedDifficulty = static_cast<float>(chunk.difficulty - 1) / 4.0f;

    // Closer chunk difficulty to target difficulty = higher score.
    float difficultyCloseness = 1.0f - std::abs(normalizedDifficulty - targetDifficulty);

    // Prefer more open chunks when platform density is higher.
    float platformMatch = 1.0f - std::abs(chunk.openRatio - difficultyConfig.platformDensity);

    // Prefer more hazardous chunks when hazard frequency is higher.
    float hazardMatch = 1.0f - std::abs(chunk.hazardRatio - difficultyConfig.hazardFrequency);

    // Simple vertical variation proxy:
    // chunks with top/bottom entrances are treated as more vertical.
    float chunkVerticalSignal =
        (chunk.entranceTop || chunk.entranceBottom) ? 1.0f : 0.0f;
    float verticalMatch = 1.0f - std::abs(chunkVerticalSignal - difficultyConfig.verticalVariation);

    // Clamp each term to avoid negative influence from extreme differences.
    difficultyCloseness = std::clamp(difficultyCloseness, 0.0f, 1.0f);
    platformMatch = std::clamp(platformMatch, 0.0f, 1.0f);
    hazardMatch = std::clamp(hazardMatch, 0.0f, 1.0f);
    verticalMatch = std::clamp(verticalMatch, 0.0f, 1.0f);

    // Average all signals so selection remains simple, readable, and stable.
    float finalScore =
        (difficultyCloseness + platformMatch + hazardMatch + verticalMatch) / 4.0f;

    // Small positive floor prevents valid chunks from becoming impossible to select.
    return std::max(0.05f, finalScore);
}


/// Apply config-driven edits to the finished chunk.
// This is where hazard/gap/platform changes become visible.
void LevelGenerator::ApplyDifficultyToGeneratedChunk(Chunk& chunk)
{
    if (!hasDifficultyConfig)
        return;

    // Debug counters so logs clearly show what difficulty changed in this chunk.
    int hazardsAdded = 0;
    int gapsCreated = 0;
    int platformsAdded = 0;


    // Higher vertical variation allows edits to happen higher in the chunk.
    int earliestEditRow = std::max(
        1,
        (chunk.height / 2) - static_cast<int>(difficultyConfig.verticalVariation * (chunk.height / 3))
    );

    // ---------------------------------------------------------------------
    // PASS 1: Add hazards and helper platforms inside the chunk
    // ---------------------------------------------------------------------
    for (int y = 1; y < chunk.height - 1; ++y)
    {
        for (int x = 1; x < chunk.width - 1; ++x)
        {
            Tile& tile = chunk.GetTile(x, y);

 
            // Add hazards to some empty tiles based on hazardFrequency.
            if (y >= earliestEditRow &&
                !tile.isSolid &&
                tile.type == TileType::Empty &&
                !tile.isHazard)
            {
                float hazardRoll = static_cast<float>(context.rng() % 1000) / 1000.0f;

                if (hazardRoll < difficultyConfig.hazardFrequency * 0.15f)
                {
                    tile.isHazard = true;
                    tile.id = 3; // matches your hazard placeholder convention
                    hazardsAdded++;
                }
            }


            // Add one-way platforms to some empty tiles based on platformDensity.
            if (y >= earliestEditRow &&
                !tile.isSolid &&
                tile.type == TileType::Empty &&
                !tile.isHazard)
            {
                float platformRoll = static_cast<float>(context.rng() % 1000) / 1000.0f;

                if (platformRoll < difficultyConfig.platformDensity * 0.06f)
                {
                    tile.type = TileType::Platform;
                    tile.id = 2;
                    tile.isOneWay = true;
                    tile.isSolid = false; // safe with your current collision assumptions
                    platformsAdded++;
                }
            }
        }
    }

    // ---------------------------------------------------------------------
    // PASS 2: Create gaps in the bottom interior floor row
    // ---------------------------------------------------------------------
    // WHY THIS CHANGE:
    // Your earlier gap logic almost never triggered because most chunk templates
    // only have solid wall tiles on the border, and the old loop skipped borders.
    //
    // This pass targets the bottom floor row inside the chunk, which gives the
    // generator real floor tiles to remove and makes gapsCreated show up in logs.
    int floorRow = chunk.height - 1;

    if (floorRow >= 0)
    {
        for (int x = 1; x < chunk.width - 1; ++x)
        {
            Tile& tile = chunk.GetTile(x, floorRow);

            if (tile.isSolid)
            {
                float gapRoll = static_cast<float>(context.rng() % 1000) / 1000.0f;

                // Higher gapFrequency = more floor gaps.
                if (gapRoll < difficultyConfig.gapFrequency * 0.25f)
                {
                    tile.isSolid = false;
                    tile.type = TileType::Empty;
                    tile.id = 0;
                    tile.isHazard = false;
                    tile.isOneWay = false;
                    gapsCreated++;
                }
            }
        }
    }


    // Print exact edits made so manual testing can prove difficulty behavior.
    LogDebug("  Difficulty edits for chunk '" + chunk.templateName +
             "': hazardsAdded=" + std::to_string(hazardsAdded) +
             ", gapsCreated=" + std::to_string(gapsCreated) +
             ", platformsAdded=" + std::to_string(platformsAdded));
}
 


// ========== PIPELINE STAGE 1: SEED INITIALIZATION ==========

void LevelGenerator::InitializeSeed(std::optional<int> seed)
{
    LogDebug("Stage 1: Seed Initialization");
    
    if (seed.has_value())
    {
        context.seed = seed.value();
        LogDebug("  Using provided seed: " + std::to_string(context.seed));
    }
    else
    {
        context.seed = static_cast<int>(std::time(nullptr));
        LogDebug("  Generated random seed: " + std::to_string(context.seed));
    }
    
    context.rng.seed(context.seed);
    LogDebug("  RNG seeded deterministically");
}

// ========== PIPELINE STAGE 2: CHUNK SELECTION ==========

void LevelGenerator::SelectChunks()
{
    LogDebug("Stage 2: Chunk Selection");

    int chunksX = (targetWidth + chunkWidth - 1) / chunkWidth;
    int chunksY = (targetHeight + chunkHeight - 1) / chunkHeight;
    int totalChunks = chunksX * chunksY;

    LogDebug("  Need " + std::to_string(totalChunks) + " chunks ("
             + std::to_string(chunksX) + "x" + std::to_string(chunksY) + ")");

    context.selectedChunkTemplates.clear();
    context.selectedChunkIds.clear();

    // If real templates are loaded, use weighted selection so difficulty config
    // influences which chunks are chosen.
    if (!loadedChunkTemplates.empty())
    {
        for (int i = 0; i < totalChunks; ++i)
        {
            float targetDifficulty = 0.5f;

            if (hasDifficultyConfig)
            {
                // Ramp target difficulty from min to max across the level.
                float progress = (totalChunks > 1)
                    ? static_cast<float>(i) / static_cast<float>(totalChunks - 1)
                    : 0.0f;

                targetDifficulty =
                    difficultyConfig.minChunkDifficulty +
                    (difficultyConfig.maxChunkDifficulty - difficultyConfig.minChunkDifficulty) * progress;
            }

            std::vector<float> weights;
            weights.reserve(loadedChunkTemplates.size());

            float totalWeight = 0.0f;
            for (const auto& chunkTemplate : loadedChunkTemplates)
            {
                float weight = hasDifficultyConfig
                    ? ScoreChunkTemplate(chunkTemplate, targetDifficulty)
                    : 1.0f;

                weights.push_back(weight);
                totalWeight += weight;
            }

            if (totalWeight <= 0.0f)
                throw std::runtime_error("No selectable chunk templates available");

            float roll =
                (static_cast<float>(context.rng() % 10000) / 10000.0f) * totalWeight;

            float cumulative = 0.0f;
            size_t selectedIndex = 0;

            for (size_t j = 0; j < weights.size(); ++j)
            {
                cumulative += weights[j];
                if (roll <= cumulative)
                {
                    selectedIndex = j;
                    break;
                }
            }

            const auto& chosen = loadedChunkTemplates[selectedIndex];
            context.selectedChunkTemplates.push_back(chosen.id);
            context.selectedChunkIds.push_back(i);

            LogDebug("  Selected chunk " + chosen.id +
                     " with difficulty=" + std::to_string(chosen.difficulty) +
                     " target=" + std::to_string(targetDifficulty));
        }
    }
    else if (chunkSources.empty())
    {
        LogDebug("  No chunk sources or templates registered, using default selection");
        for (int i = 0; i < totalChunks; ++i)
        {
            context.selectedChunkTemplates.push_back("chunk_default_" + std::to_string(i));
            context.selectedChunkIds.push_back(i);
        }
    }
    else
    {
        int chunksPerSource = totalChunks / static_cast<int>(chunkSources.size());
        int remaining = totalChunks % static_cast<int>(chunkSources.size());

        int chunkId = 0;
        for (size_t i = 0; i < chunkSources.size(); ++i)
        {
            int count = chunksPerSource + (i < static_cast<size_t>(remaining) ? 1 : 0);

            LogDebug("  Using chunk source: " + chunkSources[i]->GetName() +
                     " (providing " + std::to_string(count) + " chunks)");

            auto selected = chunkSources[i]->SelectChunks(context, count);

            for (const auto& name : selected)
            {
                context.selectedChunkTemplates.push_back(name);
                context.selectedChunkIds.push_back(chunkId++);
            }
        }
    }
    
    LogDebug("  Selected " + std::to_string(context.selectedChunkTemplates.size()) + " chunks");
}

// ========== PIPELINE STAGE 3: CHUNK GENERATION ==========

void LevelGenerator::GenerateChunks()
{
    LogDebug("Stage 3: Chunk Generation");

    context.generatedChunks.clear();

    if (chunkGenerators.empty())
    {
        LogDebug("  No chunk generators registered, using template-based default generation");
        LogDebug("  DEBUG: About to generate " +
                 std::to_string(context.selectedChunkTemplates.size()) + " chunks");

        for (size_t i = 0; i < context.selectedChunkTemplates.size(); ++i)
        {
            LogDebug("    DEBUG: Loop iteration i = " + std::to_string(i));

            Chunk chunk;
            chunk.id = static_cast<int>(i);
            chunk.templateName = context.selectedChunkTemplates[i];

            
            // If the selected chunk matches a loaded template, build real tile data
            // from that template. This makes chunk selection and difficulty settings
            // visibly affect generated output even without custom generators.
            auto templateIt = templateIndexById.find(chunk.templateName);
            if (templateIt != templateIndexById.end())
            {
                const ChunkTemplate& sourceTemplate = loadedChunkTemplates[templateIt->second];

                chunk.width = sourceTemplate.width;
                chunk.height = sourceTemplate.height;
                chunk.tiles.resize(chunk.width * chunk.height);

                for (int y = 0; y < sourceTemplate.height; ++y)
                {
                    for (int x = 0; x < sourceTemplate.width; ++x)
                    {
                        int tileId = sourceTemplate.tiles[y][x];
                        Tile& tile = chunk.GetTile(x, y);

                        tile.id = tileId;

                        // Simple tile conversion based on current chunk JSON conventions.
                        if (tileId == 1)
                        {
                            tile.type = TileType::Wall;
                            tile.isSolid = true;
                        }
                        else if (tileId == 3)
                        {
                            tile.type = TileType::Empty;
                            tile.isSolid = false;
                            tile.isHazard = true;
                        }
                        else
                        {
                            tile.type = TileType::Empty;
                            tile.isSolid = false;
                            tile.isHazard = false;
                        }
                    }
                }
            }
            else
            {
                // Fallback if a template name was selected but not found.
                chunk.width = chunkWidth;
                chunk.height = chunkHeight;
                chunk.tiles.resize(chunk.width * chunk.height);
            }

            
            // Apply config-driven post-processing so gap/hazard settings can
            // modify the generated chunk layout.
            ApplyDifficultyToGeneratedChunk(chunk);

            context.generatedChunks.push_back(chunk);
            LogDebug("  Generated chunk " + std::to_string(i) + ": " + chunk.templateName);
        }

        LogDebug("  DEBUG: Loop finished. Total chunks generated: " +
                 std::to_string(context.generatedChunks.size()));
    }
    else
    {
        LogDebug("  Using " + std::to_string(chunkGenerators.size()) +
                 " chunk generators in round-robin");

        for (size_t i = 0; i < context.selectedChunkTemplates.size(); ++i)
        {
            auto& generator = chunkGenerators[i % chunkGenerators.size()];
            LogDebug("    Generator " + generator->GetName() +
                     " creating chunk from template: " +
                     context.selectedChunkTemplates[i]);

            Chunk chunk = generator->GenerateChunk(context, context.selectedChunkTemplates[i]);
            chunk.id = static_cast<int>(i);
            chunk.width = chunkWidth;
            chunk.height = chunkHeight;

            
            // Apply config-driven difficulty adjustments after the base chunk
            // is generated so hazard/gap settings visibly affect layout.
            ApplyDifficultyToGeneratedChunk(chunk);

            context.generatedChunks.push_back(chunk);
            LogDebug("    Generated chunk " + std::to_string(i) + ": " + chunk.templateName);
        }
    }

    LogDebug("  Generated " + std::to_string(context.generatedChunks.size()) + " chunks");
}

// ========== PIPELINE STAGE 4: CHUNK STITCHING ==========

void LevelGenerator::StitchChunks()
{
    LogDebug("Stage 4: Chunk Stitching");
    
    int chunksX = (targetWidth + chunkWidth - 1) / chunkWidth;
    int chunksY = (targetHeight + chunkHeight - 1) / chunkHeight;
    int expected = chunksX * chunksY;
    
    if (static_cast<int>(context.generatedChunks.size()) != expected)
    {
        LogDebug("Warning: Generated " + std::to_string(context.generatedChunks.size()) + 
                 " chunks but expected " + std::to_string(expected));
    }
    
    if (chunkStitchers.empty())
    {
        LogDebug("  No chunk stitchers registered, using default grid layout");
        
        int index = 0;
        for (int y = 0; y < chunksY; ++y)
        {
            for (int x = 0; x < chunksX; ++x)
            {
                if (index < static_cast<int>(context.generatedChunks.size()))
                {
                    context.generatedChunks[index].gridX = x;
                    context.generatedChunks[index].gridY = y;

                    LogDebug("  Placed chunk " + std::to_string(index) + 
                             " at grid (" + std::to_string(x) + "," + std::to_string(y) + ")");
                    index++;
                }
            }
        }
    }
    else
    {
        for (auto& stitcher : chunkStitchers)
        {
            LogDebug("  Using stitcher: " + stitcher->GetName());
            stitcher->StitchChunks(context, context.generatedChunks);
        }
    }
    
    LogDebug("  Stitching complete");
}

// ========== PIPELINE STAGE 5: PLAYABILITY VALIDATION ==========

void LevelGenerator::ValidatePlayability(Tilemap& tilemap)
{
    LogDebug("Stage 5: Playability Validation");
    
    if (validators.empty())
    {
        LogDebug("  No validators registered, using default validation");
        
        bool hasEntrance = false;
        bool hasExit = false;
        
        for (int y = 0; y < targetHeight; ++y)
        {
            for (int x = 0; x < targetWidth; ++x)
            {
                if (!tilemap.IsInBounds(x, y)) continue;

                const Tile& tile = tilemap.GetTile(x, y);

                if (tile.type == TileType::Entrance)
                    hasEntrance = true;
                else if (tile.type == TileType::Exit)
                    hasExit = true;
            }
        }
        
        bool hasPlayablePath = false;
        if (hasEntrance && hasExit)
            hasPlayablePath = ValidatePathExists(tilemap);
        PlayabilityValidatorSimple validator;
    // Creates a separate validation system → follows SRP (validation is isolated)

    bool traversalValid = validator.ValidateBasicTraversal(tilemap);
    // Checks for unreachable platforms, impossible jumps, and dead zones

        context.playable = hasEntrance && hasExit && hasPlayablePath && traversalValid;
        
        LogDebug("  Default validation: " + std::string(context.playable ? "PASS" : "FAIL"));
        LogDebug("    Entrance: " + std::string(hasEntrance ? "Yes" : "No"));
        LogDebug("    Exit: " + std::string(hasExit ? "Yes" : "No"));
        LogDebug("    Path exists: " + std::string(hasPlayablePath ? "Yes" : "No"));
        LogDebug("    Traversal valid: " + std::string(traversalValid ? "Yes" : "No"));
        // Shows WHY validation failed → helps debugging generation issues
    }
    else
    {
        context.playable = true;
        
        for (auto& validator : validators)
        {
            LogDebug("  Using validator: " + validator->GetName());
            bool passed = validator->Validate(context, tilemap);
            context.playable = context.playable && passed;
            LogDebug("    Result: " + std::string(passed ? "PASS" : "FAIL"));
        }
    }
}

// ========== HELPER METHODS ==========


void LevelGenerator::PlaceDefaultEntranceAndExit(Tilemap& tilemap)
{
    if (tilemap.IsInBounds(1, 1))
    {
        Tile& entranceTile = tilemap.GetTile(1, 1);
        entranceTile.isSolid = false;
        entranceTile.type = TileType::Entrance;
        entranceTile.id = 0;
        entranceTile.isHazard = false;
        entranceTile.isOneWay = false;
    }

    if (tilemap.IsInBounds(targetWidth - 2, targetHeight - 2))
    {
        Tile& exitTile = tilemap.GetTile(targetWidth - 2, targetHeight - 2);
        exitTile.isSolid = false;
        exitTile.type = TileType::Exit;
        exitTile.id = 0;
        exitTile.isHazard = false;
        exitTile.isOneWay = false;
    }

    LogDebug("Placed default entrance and exit");
}

std::unique_ptr<Tilemap> LevelGenerator::BuildTilemapFromChunks()
{
    LogDebug("Building final tilemap from chunks");
    
    // FIXED: Tilemap now requires (width, height, tileWidth, tileHeight)
    auto tilemap = std::make_unique<Tilemap>(targetWidth, targetHeight, tileSize, tileSize);
    
    for (const auto& chunk : context.generatedChunks)
    {
        if (chunk.gridX < 0 || chunk.gridY < 0)
        {
            LogDebug("  Warning: Chunk " + std::to_string(chunk.id) + " has invalid grid position");
            continue;
        }
        
        int baseX = chunk.gridX * chunkWidth;
        int baseY = chunk.gridY * chunkHeight;
        
        for (int cy = 0; cy < chunk.height; ++cy)
        {
            for (int cx = 0; cx < chunk.width; ++cx)
            {
                int worldX = baseX + cx;
                int worldY = baseY + cy;
                
                if (tilemap->IsInBounds(worldX, worldY))
                {
                    tilemap->GetTile(worldX, worldY) = chunk.GetTile(cx, cy);
                }
            }
        }
    }
    
    LogDebug("  Tilemap built: " + std::to_string(targetWidth) + "x" + std::to_string(targetHeight));
    return tilemap;
}

bool LevelGenerator::ValidatePathExists(const Tilemap& tilemap) const
{
    std::pair<int, int> entrance = {-1, -1};
    std::pair<int, int> exitPos = {-1, -1};
    
    for (int y = 0; y < targetHeight; ++y)
    {
        for (int x = 0; x < targetWidth; ++x)
        {
            if (!tilemap.IsInBounds(x, y)) continue;

            const Tile& tile = tilemap.GetTile(x, y);

            if (tile.type == TileType::Entrance)
                entrance = {x, y};
            else if (tile.type == TileType::Exit)
                exitPos = {x, y};
        }
    }
    
    if (entrance.first == -1 || exitPos.first == -1)
        return false;
    
    std::vector<std::vector<bool>> visited(targetHeight, std::vector<bool>(targetWidth, false));
    std::queue<std::pair<int, int>> queue;
    
    const int dx[] = {0, 1, 0, -1};
    const int dy[] = {-1, 0, 1, 0};
    
    queue.push(entrance);
    visited[entrance.second][entrance.first] = true;
    
    while (!queue.empty())
    {
        auto [x, y] = queue.front();
        queue.pop();
        
        if (x == exitPos.first && y == exitPos.second)
            return true;
        
        for (int dir = 0; dir < 4; ++dir)
        {
            int nx = x + dx[dir];
            int ny = y + dy[dir];
            
            if (!tilemap.IsInBounds(nx, ny)) continue;
            if (visited[ny][nx]) continue;
            
            const Tile& tile = tilemap.GetTile(nx, ny);

            if (!tile.isSolid || tile.type == TileType::Exit)
            {
                visited[ny][nx] = true;
                queue.push({nx, ny});
            }
        }
    }
    
    return false;
}

void LevelGenerator::LogDebug(const std::string& message) const
{
    if (debugMode)
        std::cout << "[LevelGenerator] " << message << std::endl;
}


// Force one simple open path from near the entrance to near the exit.
// This is a simple safety net so validation can find a path even if
// chunk stitching is not fully connectivity-aware yet.
void LevelGenerator::ForceSimplePath(Tilemap& tilemap)
{
    int x = 1;
    int y = 1;

    int targetX = targetWidth - 2;
    int targetY = targetHeight - 2;

    // Open a horizontal corridor from left to right.
   // CHANGE #16: Do NOT overwrite entrance/exit tiles
while (x < targetX)
{
    Tile& tile = tilemap.GetTile(x, y);

    // Protect special tiles
    if (tile.type != TileType::Entrance && tile.type != TileType::Exit)
    {
        tile.isSolid = false;
        tile.type = TileType::Empty;
        tile.id = 0;
        tile.isHazard = false;
        tile.isOneWay = false;
    }

    ++x;
}

while (y < targetY)
{
    Tile& tile = tilemap.GetTile(x, y);

    // Protect special tiles
    if (tile.type != TileType::Entrance && tile.type != TileType::Exit)
    {
        tile.isSolid = false;
        tile.type = TileType::Empty;
        tile.id = 0;
        tile.isHazard = false;
        tile.isOneWay = false;
    }

    ++y;
}

    LogDebug("Forced simple path from entrance area to exit area");
}
// ========== EXTENSION POINT REGISTRATION ==========

void LevelGenerator::RegisterChunkSource(std::shared_ptr<ChunkSource> source)
{
    if (source)
    {
        chunkSources.push_back(source);
        LogDebug("Registered chunk source: " + source->GetName());
    }
}

void LevelGenerator::RegisterChunkGenerator(std::shared_ptr<ChunkGenerator> generator)
{
    if (generator)
    {
        chunkGenerators.push_back(generator);
        LogDebug("Registered chunk generator: " + generator->GetName());
    }
}

void LevelGenerator::RegisterChunkStitcher(std::shared_ptr<ChunkStitcher> stitcher)
{
    if (stitcher)
    {
        chunkStitchers.push_back(stitcher);
        LogDebug("Registered chunk stitcher: " + stitcher->GetName());
    }
}

void LevelGenerator::RegisterValidator(std::shared_ptr<LevelValidator> validator)
{
    if (validator)
    {
        validators.push_back(validator);
        LogDebug("Registered validator: " + validator->GetName());
    }
}

