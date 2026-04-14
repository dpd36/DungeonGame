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
// Filtering by BIOME ID (decoded from PBBDDD)
// -----------------------------------------------------------------------------
std::vector<ChunkRegistry::ChunkId> ChunkRegistry::GetChunksForBiomeId(int biomeId)
{
    std::vector<ChunkId> result;

    for (const auto& c : chunks)
    {
        int idBiome = DecodeBiomeFromChunkId(c.id);
        if (idBiome == biomeId)
            result.push_back(c.id);
    }

    if (result.empty())
    {
        Log::Warning("ChunkRegistry",
                     "GetChunksForBiomeId: No chunks found for biome ID %d",
                     biomeId);
    }

    return result;
}

std::optional<ChunkRegistry::ChunkId> ChunkRegistry::GetRandomChunkForBiomeId(
    int biomeId,
    std::mt19937& rng)
{
    auto list = GetChunksForBiomeId(biomeId);
    if (list.empty())
        return std::nullopt;

    std::uniform_int_distribution<size_t> dist(0, list.size() - 1);
    return list[dist(rng)];
}

// -----------------------------------------------------------------------------
// Random selection from list
// -----------------------------------------------------------------------------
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
