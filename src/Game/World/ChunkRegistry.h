#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <functional>
#include <random>

#include "Game/World/ChunkTemplate.h"

namespace Game
{

// -----------------------------------------------------------------------------
// ChunkRegistryEntry  (MACHINE-ONLY VERSION)
// -----------------------------------------------------------------------------
// ⚠️  ARCHITECTURAL WARNING — DO NOT REMOVE ⚠️
//
//   PBBDDD IS THE AUTHORITATIVE CHUNK ID ENCODING.
//   ------------------------------------------------
//   P  = 9 (chunk namespace)
//   BB = biome ID (00–99)
//   DDD = chunk index within biome
//
//   • The biome MUST be decoded from the numeric ID.
//   • The registry MUST NOT contain human-readable biome or name fields.
//   • The engine MUST NOT read biome or name from JSON.
//   • Any human-readable metadata belongs in comments or external docs.
//
//   This invariant prevents drift, ensures deterministic biome selection,
//   and avoids Hyrum’s Law where arbitrary JSON fields become de facto API.
//
// -----------------------------------------------------------------------------
struct ChunkRegistryEntry
{
    int id;                         // PBBDDD numeric ID (authoritative)
    std::string path;               // ABSOLUTE path to chunk JSON

    int difficulty = 1;             // Difficulty rating (machine-used)
    std::string description;        // Optional human description (ignored by engine)

    // Tileset metadata (ABSOLUTE paths)
    std::string tilesetPath;        // PNG tilesheet
    std::string tilesetMetadata;    // Tileset metadata JSON
};

// -----------------------------------------------------------------------------
// ChunkRegistry
// -----------------------------------------------------------------------------
class ChunkRegistry
{
public:
    using ChunkId = int;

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

    // -------------------------------------------------------------------------
    // Filtering (NOW USES BIOME ID DECODED FROM PBBDDD)
    // -------------------------------------------------------------------------
    static std::vector<ChunkId> GetChunksForBiomeId(int biomeId);
    static std::optional<ChunkId> GetRandomChunkForBiomeId(int biomeId, std::mt19937& rng);

    // -------------------------------------------------------------------------
    // Random selection from a list (used by LevelGenerator)
    // -------------------------------------------------------------------------
    static std::optional<const ChunkTemplate*> GetRandomFromList(
        const std::vector<const ChunkTemplate*>& list,
        std::mt19937& rng);

    // Dimension queries
    static std::pair<int,int> GetChunkDimensions(ChunkId id);

    // Difficulty utilities
    static std::pair<int,int> GetDifficultyRange();

    // Iteration
    static void ForEachChunk(const std::function<void(const ChunkTemplate&)>& fn);

    // -------------------------------------------------------------------------
    // Biome decoding utility (PBBDDD → BB)
    // -------------------------------------------------------------------------
    static int DecodeBiomeFromChunkId(ChunkId id)
    {
        return (id / 1000) % 100;
    }

private:
    static std::vector<ChunkTemplate> chunks;               // Loaded templates
    static std::unordered_map<int, size_t> idLookup;        // ID → index
    static std::vector<ChunkRegistryEntry> registryEntries; // Raw registry data
};

} // namespace Game
