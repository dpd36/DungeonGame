// ============================================================================
// LevelGenerator.h
// ----------------------------------------------------------------------------
// SCRUM‑135 Update Notes
// ----------------------
// • Retained old TileType enum as commented historical reference.
// • Updated includes to match SCRUM‑135 world architecture.
// • Normalized documentation style to match Engine, Tilemap, Collision.
// • Ensured Chunk uses unified Tile + TileType system.
// • Cleaned formatting, clarified responsibilities, added architectural notes.
// ----------------------------------------------------------------------------
//
// Architectural Context
// ---------------------
// LevelGenerator is a GAME‑LEVEL system responsible for *creating* levels,
// not running them. It executes BEFORE runtime and outputs a fully assembled
// Tilemap compatible with the SCRUM‑135 world model.
//
// Responsibilities
// ----------------
// • Deterministic procedural generation (seeded).
// • Chunk selection, generation, stitching, and validation.
// • Produces a complete Tilemap for the game world.
// • Provides extension points for custom generation stages.
//
// Forward Compatibility
// ---------------------
// • Modular chunk pipeline supports future biomes, difficulty scaling,
//   and editor‑driven generation.
// • LevelData is move‑only to avoid deep copies of large tilemaps.
// ============================================================================

#pragma once
#include "Game/Difficulty/DifficultyConfig.h"
#include "Game/World/ChunkTemplate.h"
#include <unordered_map>
#include "Game/World/Tilemap.h"
#include "Game/World/TileType.h"
#include <string>
#include <functional>
#include <memory>
#include <vector>
#include <random>
#include <optional>
#include <stdexcept>

/**   THIS IS ALREADY DEFINED (kept for historical reference)
 * TileType
 * --------
 * Constants for tile identification
 */
/*
enum TileType {
    TILE_EMPTY = 0,
    TILE_SOLID = 1,
    TILE_PLATFORM = 2,
    TILE_EXIT = 3,
    TILE_ENTRANCE = 4
};
*/

// Forward declarations for pipeline stage interfaces
class ChunkSource;
class ChunkGenerator;
class ChunkStitcher;
class LevelValidator;


/**
 * Chunk
 * -----
 * Represents a single chunk of level data (a smaller tile grid).
 */
struct Chunk
{
    int id;                          // Unique identifier for this chunk
    int width;                       // Width in tiles
    int height;                      // Height in tiles
    std::vector<Tile> tiles;         // Tile data (row-major)
    std::string templateName;        // Name of source template (if any)
    
    // Metadata for stitching (positions are set during stitching stage)
    int gridX = -1;                   // Position in chunk grid
    int gridY = -1;
    
    // Helper to get tile at local coordinates
    Tile& GetTile(int x, int y) 
    { 
        return tiles[y * width + x]; 
    }
    
    const Tile& GetTile(int x, int y) const 
    { 
        return tiles[y * width + x]; 
    }
    
    // Check if local coordinates are valid
    bool IsInBounds(int x, int y) const
    {
        return x >= 0 && x < width && y >= 0 && y < height;
    }
};
/**
 * LevelData
 * ---------
 * Complete level output from the generator.
 * Contains both the tilemap and metadata about the level.
 */
struct LevelData
{
    std::unique_ptr<Tilemap> tilemap;  // Final tile grid
    int seed;                           // Seed used for generation
    bool isValid;                        // Whether level passed validation
    std::vector<std::string> warnings;   // Any generation warnings
    
    // Constructor - creates empty level data
    explicit LevelData(int seedValue)
        : tilemap(nullptr)
        , seed(seedValue)
        , isValid(false)
    {}
    
    // Constructor with dimensions - creates tilemap
    LevelData(int width, int height, int tileSizePx, int seedValue)
    : tilemap(std::make_unique<Tilemap>(width, height, tileSizePx, tileSizePx))

        , seed(seedValue)
        , isValid(false)
    {}
    
    // Move constructor
    LevelData(LevelData&& other) noexcept
        : tilemap(std::move(other.tilemap))
        , seed(other.seed)
        , isValid(other.isValid)
        , warnings(std::move(other.warnings))
    {}
    
    // Move assignment
    LevelData& operator=(LevelData&& other) noexcept
    {
        if (this != &other)
        {
            tilemap = std::move(other.tilemap);
            seed = other.seed;
            isValid = other.isValid;
            warnings = std::move(other.warnings);
        }
        return *this;
    }
    
    // Disable copy
    LevelData(const LevelData&) = delete;
    LevelData& operator=(const LevelData&) = delete;
    
    // Destructor
    ~LevelData() = default;
};

/**
 * GenerationContext
 * -----------------
 * Shared context passed through pipeline stages.
 */
struct GenerationContext
{
    // Configuration
    int seed;                          // Current seed
    int levelWidth;                    // Target level width (in tiles)
    int levelHeight;                    // Target level height (in tiles)
    int chunkWidth;                     // Standard chunk width
    int chunkHeight;                     // Standard chunk height
    int tileSize;                       // Tile size in pixels
    
    // Stage 1: Seed initialized here
    
    // Stage 2: Chunk Selection output
    std::vector<std::string> selectedChunkTemplates;
    std::vector<int> selectedChunkIds;
    
    // Stage 3: Chunk Generation output
    std::vector<Chunk> generatedChunks;
    
    // Stage 4: Stitching output (positions set in chunks)
    
    // Stage 5: Validation result
    bool playable = false;
    
    // Random number generator (seeded deterministically)
    std::mt19937 rng;
    
    // Constructor
    GenerationContext(int width, int height, int chunkW, int chunkH, int tileSz)
        : levelWidth(width)
        , levelHeight(height)
        , chunkWidth(chunkW)
        , chunkHeight(chunkH)
        , tileSize(tileSz)
        , rng(0) // Will be reseeded during seed initialization
    {}
};

/**
 * LevelGenerator
 * --------------
 * Main generator class with modular pipeline stages.
 */
class LevelGenerator
{
public:
    /**
     * Constructor
     * -----------
     * @param levelWidth  Target level width in tiles
     * @param levelHeight Target level height in tiles
     * @param chunkWidth  Standard chunk width in tiles
     * @param chunkHeight Standard chunk height in tiles
     * @param tileSize    Tile size in pixels
     * @throws std::invalid_argument if dimensions are invalid
     */
    LevelGenerator(int levelWidth, int levelHeight, 
                   int chunkWidth, int chunkHeight, int tileSize);
    
    /**
     * Destructor
     */
    ~LevelGenerator() = default;
    
    /**
     * GenerateLevel
     * -------------
     * Main public API - runs the entire generation pipeline.
     * @param seed Optional seed (if not provided, random seed generated)
     * @return Complete LevelData with tilemap and metadata
     */
    LevelData GenerateLevel(std::optional<int> seed = std::nullopt);

        /**
     * LoadDifficultyConfig
     * --------------------
     * Loads difficulty settings from a JSON file so generation behavior can
     * be changed without hard-coding values in the generator.
     *
     * @param path Path to the difficulty config JSON file
     * @return true if loaded successfully, false if defaults are kept
     */
    bool LoadDifficultyConfig(const std::string& path);
    
    /**
     * GetLastContext
     * --------------
     * Returns the context from the last generation run.
     * Useful for debugging and preview mode.
     */
    const GenerationContext& GetLastContext() const { return context; }
    
    // ========== EXTENSION POINTS ==========
    
    /**
     * RegisterChunkSource
     * -------------------
     * Add a custom chunk source (for biome selection, difficulty scaling, etc.)
     */
    void RegisterChunkSource(std::shared_ptr<ChunkSource> source);
    
    /**
     * RegisterChunkGenerator
     * ----------------------
     * Add a custom chunk generator (for procedural generation algorithms)
     */
    void RegisterChunkGenerator(std::shared_ptr<ChunkGenerator> generator);
    
    /**
     * RegisterChunkStitcher
     * ---------------------
     * Add a custom stitcher (for different connection patterns)
     */
    void RegisterChunkStitcher(std::shared_ptr<ChunkStitcher> stitcher);
    
    /**
     * RegisterValidator
     * -----------------
     * Add a custom validator (for different playability criteria)
     */
    void RegisterValidator(std::shared_ptr<LevelValidator> validator);
    
    /**
     * SetDebugMode
     * ------------
     * Enable/disable debug output
     */
    void SetDebugMode(bool enabled) { debugMode = enabled; }

    // Disable copy
    LevelGenerator(const LevelGenerator&) = delete;
    LevelGenerator& operator=(const LevelGenerator&) = delete;

private:
    // ========== PIPELINE STAGES ==========
    
    /**
     * Stage 1: InitializeSeed
     * -----------------------
     * Sets up deterministic random generation.
     * @param seed Optional seed (generates random if not provided)
     */
    void InitializeSeed(std::optional<int> seed);
    
    /**
     * Stage 2: SelectChunks
     * ---------------------
     * Chooses which chunks to use for generation.
     */
    void SelectChunks();
    
    /**
     * Stage 3: GenerateChunks
     * -----------------------
     * Generates individual chunk data.
     */
    void GenerateChunks();
    
    /**
     * Stage 4: StitchChunks
     * ---------------------
     * Connects chunks into a coherent level layout.
     */
    void StitchChunks();
    
    /**
     * Stage 5: ValidatePlayability
     * ----------------------------
     * Verifies the level is traversable.
     * @param tilemap The tilemap to validate
     */
    void ValidatePlayability(Tilemap& tilemap);
    
    // ========== HELPER METHODS ==========
    
    /**
     * BuildTilemapFromChunks
     * ----------------------
     * Helper method to assemble final tilemap from stitched chunks.
     * @return Unique pointer to the assembled tilemap
     */
    std::unique_ptr<Tilemap> BuildTilemapFromChunks();
    
    /**
     * ValidatePathExists
     * ------------------
     * Performs BFS to check if entrance can reach exit.
     * @param tilemap The tilemap to validate
     * @return True if a valid path exists
     */
    bool ValidatePathExists(const Tilemap& tilemap) const;
    
    /**
     * LogDebug
     * --------
     * Output debug information if debug mode is enabled.
     */
    void LogDebug(const std::string& message) const;

        /**
     * ForceSimplePath
     * ---------------
     * Creates one simple guaranteed open path from the entrance side of the map
     * to the exit side so default validation has a traversable route to test.
     */
    void ForceSimplePath(Tilemap& tilemap);
    
 /**
     * LoadChunkTemplatesFromDirectory
     * -------------------------------
     * Loads chunk templates from disk so SelectChunks can score real template
     * data instead of using placeholder names only.
     */
    void LoadChunkTemplatesFromDirectory(const std::string& directory);

    /**
     * ScoreChunkTemplate
     * ------------------
     * Produces a simple weight for a chunk template based on the active
     * difficulty configuration.
     *
     * Higher score = more likely to be selected.
     */
    float ScoreChunkTemplate(const ChunkTemplate& chunk, float targetDifficulty) const;

    /**
     * ApplyDifficultyToGeneratedChunk
     * -------------------------------
     * Performs conservative tile edits after chunk generation so hazard
     * frequency and gap frequency visibly affect the generated result.
     */
    void ApplyDifficultyToGeneratedChunk(Chunk& chunk);

    //places a simple entrance and exit so validation is not guaranteed to fail
    void PlaceDefaultEntranceAndExit(Tilemap& tilemap);

    // Active difficulty settings loaded from JSON
    DifficultyConfig difficultyConfig;
    bool hasDifficultyConfig = false;

      // Loaded chunk templates used for weighted selection
    std::vector<ChunkTemplate> loadedChunkTemplates;
    std::unordered_map<std::string, size_t> templateIndexById;

    // Configuration
    int targetWidth;
    int targetHeight;
    int chunkWidth;
    int chunkHeight;
    int tileSize;
    bool debugMode = false;
    
    // Current generation context
    GenerationContext context;
    
    // Extension points
    std::vector<std::shared_ptr<ChunkSource>> chunkSources;
    std::vector<std::shared_ptr<ChunkGenerator>> chunkGenerators;
    std::vector<std::shared_ptr<ChunkStitcher>> chunkStitchers;
    std::vector<std::shared_ptr<LevelValidator>> validators;
};

// ========== INTERFACES FOR EXTENSION ==========

/**
 * ChunkSource Interface
 * ---------------------
 * Responsible for selecting which chunks to use.
 */
class ChunkSource
{
public:
    virtual ~ChunkSource() = default;
    virtual std::vector<std::string> SelectChunks(GenerationContext& context, int count) = 0;
    virtual std::string GetName() const = 0;
};

/**
 * ChunkGenerator Interface
 * ------------------------
 * Responsible for generating individual chunk data.
 */
class ChunkGenerator
{
public:
    virtual ~ChunkGenerator() = default;
    virtual Chunk GenerateChunk(GenerationContext& context, const std::string& chunkId) = 0;
    virtual std::string GetName() const = 0;
};

/**
 * ChunkStitcher Interface
 * -----------------------
 * Responsible for connecting chunks into a coherent level.
 */
class ChunkStitcher
{
public:
    virtual ~ChunkStitcher() = default;
    virtual void StitchChunks(GenerationContext& context, std::vector<Chunk>& chunks) = 0;
    virtual std::string GetName() const = 0;
};

/**
 * LevelValidator Interface
 * ------------------------
 * Responsible for verifying level playability.
 */
class LevelValidator
{
public:
    virtual ~LevelValidator() = default;
    virtual bool Validate(GenerationContext& context, const Tilemap& tilemap) = 0;
    virtual std::string GetName() const = 0;
};