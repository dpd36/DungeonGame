#include "Game/World/ChunkRegistry.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{

// -----------------------------------------------------------------------------
// Static storage
// -----------------------------------------------------------------------------
std::vector<ChunkTemplate> ChunkRegistry::chunks;
std::unordered_map<int, size_t> ChunkRegistry::idLookup;
std::vector<ChunkRegistryEntry> ChunkRegistry::registryEntries;

// -----------------------------------------------------------------------------
// AddEntry
// -----------------------------------------------------------------------------
// Populated EXCLUSIVELY by LoadChunkRegistry.
// Paths are already resolved to absolute before insertion.
//
void ChunkRegistry::AddEntry(const ChunkRegistryEntry& entry)
{
    registryEntries.push_back(entry);
}

// -----------------------------------------------------------------------------
// GetEntries
// -----------------------------------------------------------------------------
const std::vector<ChunkRegistryEntry>& ChunkRegistry::GetEntries()
{
    return registryEntries;
}

// -----------------------------------------------------------------------------
// Register
// -----------------------------------------------------------------------------
// Called EXCLUSIVELY by LoadChunkTemplates after a ChunkTemplate is fully loaded.
//
bool ChunkRegistry::Register(ChunkId id, const ChunkTemplate& ct)
{
    if (id <= 0)
    {
        Log::Error("ChunkRegistry",
                   "Attempted to register chunk with invalid ID %d",
                   id);
        return false;
    }

    if (idLookup.count(id) > 0)
    {
        Log::Error("ChunkRegistry",
                   "Duplicate chunk ID detected: %d",
                   id);
        return false;
    }

    idLookup[id] = chunks.size();
    chunks.push_back(ct);
    return true;
}

// -----------------------------------------------------------------------------
// Lookup
// -----------------------------------------------------------------------------
ChunkTemplate* ChunkRegistry::GetById(ChunkId id)
{
    auto it = idLookup.find(id);
    if (it == idLookup.end())
    {
        Log::Warning("ChunkRegistry",
                     "GetById: Unknown chunk ID '%d'",
                     id);
        return nullptr;
    }
    return &chunks[it->second];
}

const ChunkTemplate* ChunkRegistry::GetById(ChunkId id, bool)
{
    auto it = idLookup.find(id);
    if (it == idLookup.end())
    {
        Log::Warning("ChunkRegistry",
                     "GetById(const): Unknown chunk ID '%d'",
                     id);
        return nullptr;
    }
    return &chunks[it->second];
}

const ChunkTemplate& ChunkRegistry::GetTemplate(ChunkId id)
{
    auto it = idLookup.find(id);
    if (it == idLookup.end())
    {
        Log::Error("ChunkRegistry",
                   "GetTemplate: Unknown chunk ID '%d'",
                   id);
        throw std::runtime_error("ChunkRegistry: Unknown chunk ID");
    }
    return chunks[it->second];
}

bool ChunkRegistry::HasChunk(ChunkId id)
{
    return idLookup.count(id) > 0;
}

// -----------------------------------------------------------------------------
// Bulk access
// -----------------------------------------------------------------------------
std::vector<const ChunkTemplate*> ChunkRegistry::GetAll()
{
    std::vector<const ChunkTemplate*> result;
    result.reserve(chunks.size());

    for (const auto& c : chunks)
        result.push_back(&c);

    return result;
}

// -----------------------------------------------------------------------------
// Filtering
// -----------------------------------------------------------------------------
std::vector<const ChunkTemplate*> ChunkRegistry::FilterByBiome(const std::string& biome)
{
    std::vector<const ChunkTemplate*> result;

    for (const auto& c : chunks)
        if (c.biome == biome)
            result.push_back(&c);

    if (result.empty())
    {
        Log::Warning("ChunkRegistry",
                     "FilterByBiome: No chunks found for biome '%s'",
                     biome.c_str());
    }

    return result;
}

std::vector<const ChunkTemplate*> ChunkRegistry::FilterByDifficulty(int min, int max)
{
    std::vector<const ChunkTemplate*> result;

    for (const auto& c : chunks)
        if (c.difficulty >= min && c.difficulty <= max)
            result.push_back(&c);

    return result;
}

std::vector<const ChunkTemplate*> ChunkRegistry::FilterByEntrances(
    bool left, bool right, bool top, bool bottom)
{
    std::vector<const ChunkTemplate*> result;

    for (const auto& c : chunks)
    {
        if (c.entranceLeft   == left   &&
            c.entranceRight  == right  &&
            c.entranceTop    == top    &&
            c.entranceBottom == bottom)
        {
            result.push_back(&c);
        }
    }

    return result;
}

// -----------------------------------------------------------------------------
// Biome utilities
// -----------------------------------------------------------------------------
std::vector<std::string> ChunkRegistry::GetBiomeList()
{
    std::unordered_map<std::string, bool> seen;
    std::vector<std::string> result;

    for (const auto& c : chunks)
    {
        if (!seen[c.biome])
        {
            seen[c.biome] = true;
            result.push_back(c.biome);
        }
    }

    if (result.empty())
    {
        Log::Warning("ChunkRegistry",
                     "GetBiomeList: No biomes registered.");
    }

    return result;
}

std::vector<ChunkRegistry::ChunkId> ChunkRegistry::GetChunksForBiome(const std::string& biome)
{
    std::vector<ChunkId> result;

    for (const auto& c : chunks)
        if (c.biome == biome)
            result.push_back(c.id);

    if (result.empty())
    {
        Log::Warning("ChunkRegistry",
                     "GetChunksForBiome: No chunks found for biome '%s'",
                     biome.c_str());
    }

    return result;
}

// -----------------------------------------------------------------------------
// Random selection
// -----------------------------------------------------------------------------
std::optional<ChunkRegistry::ChunkId> ChunkRegistry::GetRandomChunkForBiome(
    const std::string& biome,
    std::mt19937& rng)
{
    auto list = GetChunksForBiome(biome);
    if (list.empty())
        return std::nullopt;

    std::uniform_int_distribution<size_t> dist(0, list.size() - 1);
    return list[dist(rng)];
}

std::optional<const ChunkTemplate*> ChunkRegistry::GetRandomFromList(
    const std::vector<const ChunkTemplate*>& list,
    std::mt19937& rng)
{
    if (list.empty())
        return std::nullopt;

    std::uniform_int_distribution<size_t> dist(0, list.size() - 1);
    return list[dist(rng)];
}

// -----------------------------------------------------------------------------
// Dimension queries
// -----------------------------------------------------------------------------
std::pair<int,int> ChunkRegistry::GetChunkDimensions(ChunkId id)
{
    const ChunkTemplate& c = GetTemplate(id);
    return { c.width, c.height };
}

// -----------------------------------------------------------------------------
// Difficulty utilities
// -----------------------------------------------------------------------------
std::pair<int,int> ChunkRegistry::GetDifficultyRange()
{
    if (chunks.empty())
        return {0, 0};

    int min = chunks[0].difficulty;
    int max = chunks[0].difficulty;

    for (const auto& c : chunks)
    {
        min = std::min(min, c.difficulty);
        max = std::max(max, c.difficulty);
    }

    return {min, max};
}

// -----------------------------------------------------------------------------
// Iteration
// -----------------------------------------------------------------------------
void ChunkRegistry::ForEachChunk(const std::function<void(const ChunkTemplate&)>& fn)
{
    for (const auto& c : chunks)
        fn(c);
}

} // namespace Game
