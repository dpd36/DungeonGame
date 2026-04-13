#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <functional>

#include "Game/World/ChunkTemplate.h"

namespace Game
{

// -----------------------------------------------------------------------------
// ChunkRegistryEntry
// -----------------------------------------------------------------------------
// Mirrors the structure of ChunkRegistry.json.
//
// Populated EXCLUSIVELY by LoadChunkRegistry:
//   • LoadChunkRegistry loads ChunkRegistry.json
//   • Resolves ALL paths to absolute
//   • Populates ChunkRegistry::registryEntries
//
// LoadChunkTemplates then uses these entries to:
//   • Load chunk JSON
//   • Load tileset metadata (TilesetRegistry)
//   • Construct and register ChunkTemplate objects
//
struct ChunkRegistryEntry
{
    int id;                         // PBBDDD numeric ID
    std::string path;               // ABSOLUTE path to chunk JSON
    std::string name;               // Human-readable name
    std::string biome;              // Biome tag
    int difficulty = 1;             // Difficulty rating
    std::string description;        // Optional description

    // Tileset metadata (ABSOLUTE paths)
    std::string tilesetPath;        // PNG tilesheet
    std::string tilesetMetadata;    // Tileset metadata JSON
};

// -----------------------------------------------------------------------------
// ChunkRegistry
// -----------------------------------------------------------------------------
// Stores:
//   • Raw registry entries (ChunkRegistryEntry)
//   • Fully-loaded ChunkTemplate objects
//
// Registry entries are populated by LoadChunkRegistry.
// Templates are loaded and registered by LoadChunkTemplates.
//
class ChunkRegistry
{
public:
    using ChunkId = int;
    // -------------------------------------------------------------------------
    // Fallback chunk ID
    // -------------------------------------------------------------------------
    // Used when a biome has no available chunk templates.
    // Prevents empty levels and keeps generation stable.
    static constexpr ChunkId FALLBACK_CHUNK_ID = 900000;

    // RegistryEntry access (populated by LoadChunkRegistry)
    static void AddEntry(const ChunkRegistryEntry& entry);
    static const std::vector<ChunkRegistryEntry>& GetEntries();

    // Register a fully-loaded ChunkTemplate (called by LoadChunkTemplates)
    static bool Register(ChunkId id, const ChunkTemplate& ct);

    // Lookup
    static ChunkTemplate* GetById(ChunkId id);
    static const ChunkTemplate* GetById(ChunkId id, bool);
    static const ChunkTemplate& GetTemplate(ChunkId id);
    static bool HasChunk(ChunkId id);

    // Bulk access
    static std::vector<const ChunkTemplate*> GetAll();

    // Filtering
    static std::vector<const ChunkTemplate*> FilterByBiome(const std::string& biome);
    static std::vector<const ChunkTemplate*> FilterByDifficulty(int min, int max);
    static std::vector<const ChunkTemplate*> FilterByEntrances(
        bool left, bool right, bool top, bool bottom);

    // Biome utilities
    static std::vector<std::string> GetBiomeList();
    static std::vector<ChunkId> GetChunksForBiome(const std::string& biome);

    // Random selection
    static std::optional<ChunkId> GetRandomChunkForBiome(
        const std::string& biome,
        std::mt19937& rng);

    static std::optional<const ChunkTemplate*> GetRandomFromList(
        const std::vector<const ChunkTemplate*>& list,
        std::mt19937& rng);

    // Dimension queries
    static std::pair<int,int> GetChunkDimensions(ChunkId id);

    // Difficulty utilities
    static std::pair<int,int> GetDifficultyRange();

    // Iteration
    static void ForEachChunk(const std::function<void(const ChunkTemplate&)>& fn);

private:
    static std::vector<ChunkTemplate> chunks;               // Loaded templates
    static std::unordered_map<int, size_t> idLookup;        // ID → index
    static std::vector<ChunkRegistryEntry> registryEntries; // Raw registry data
};

} // namespace Game
