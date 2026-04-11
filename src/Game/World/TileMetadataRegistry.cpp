/**
 * ============================================================================
 * @file TileMetadataRegistry.cpp
 * @brief Global registry for tile metadata definitions.
 *
 * OVERVIEW
 * --------
 * TileMetadataRegistry stores gameplay metadata for each tile ID:
 *   • collision + physics
 *   • hazards
 *   • breakable tiles
 *   • doors + switches
 *   • biome-driven spawn pools
 *
 * JSON FORMAT (REAL STRUCTURE)
 * ----------------------------
 * {
 *   "tiles": {
 *      "01": { "label": "...", "solid": true, "uvIndex": 1 },
 *      "31": { "label": "...", "solid": false, "uvIndex": 1 }
 *   }
 * }
 *
 * IMPORTANT:
 *   • Keys are STRING tile IDs ("01", "31")
 *   • They must be converted to integers
 *   • uvIndex overrides the PNG tile index
 *
 * LOADING PIPELINE
 * ----------------
 * 1. SystemLoader parses TileMetadata.json
 * 2. For each entry inside "tiles" → Register(tileIdString, jsonObject)
 * 3. After all entries → Finalize()
 *
 * Finalize() builds a dense vector for fast index-based lookup.
 *
 * ============================================================================
 */

#include "Game/World/TileMetadataRegistry.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    std::unordered_map<int, TileMetadata> TileMetadataRegistry::registry;
    std::vector<TileMetadata> TileMetadataRegistry::dense;

    // -------------------------------------------------------------------------
    // Register (called once per JSON entry inside "tiles")
    // -------------------------------------------------------------------------
    void TileMetadataRegistry::Register(const std::string& idString,
                                        const nlohmann::json& j)
    {
        // Convert string key ("01") → integer (1)
        int id = 0;
        try
        {
            id = std::stoi(idString);
        }
        catch (...)
        {
            Log::Error("TileMetadataRegistry",
                        "Invalid tile ID key: '%s'", idString.c_str());
            return;
        }

        TileMetadata meta;

        // ---------------------------------------------------------------------
        // UV override (PNG tile index)
        // ---------------------------------------------------------------------
        meta.uvIndex = j.value("uvIndex", -1);   // -1 = fallback to tileID - 1

        // ---------------------------------------------------------------------
        // Collision + physics
        // ---------------------------------------------------------------------
        meta.solid         = j.value("solid", false);
        meta.friction      = j.value("friction", 1.0f);
        meta.slope         = j.value("slope", false);
        meta.slopeNormalX  = j.value("slopeNormalX", 0.0f);
        meta.slopeNormalY  = j.value("slopeNormalY", -1.0f);
        meta.slopeStrength = j.value("slopeStrength", 0.0f);
        meta.ladder        = j.value("ladder", false);

        // ---------------------------------------------------------------------
        // Hazards
        // ---------------------------------------------------------------------
        meta.hazard          = j.value("hazard", false);
        meta.damagePerSecond = j.value("damagePerSecond", 0.0f);
        meta.water           = j.value("water", false);
        meta.slow            = j.value("slow", 1.0f);
        meta.gas             = j.value("gas", false);
        meta.lava            = j.value("lava", false);
        meta.sink            = j.value("sink", false);
        meta.sinkSpeed       = j.value("sinkSpeed", 0.0f);

        // ---------------------------------------------------------------------
        // Breakable tiles
        // ---------------------------------------------------------------------
        meta.breakable = j.value("breakable", false);
        meta.breakTime = j.value("breakTime", 0.0f);

        // ---------------------------------------------------------------------
        // Doors + switches
        // ---------------------------------------------------------------------
        meta.door       = j.value("door", false);
        meta.locked     = j.value("locked", false);
        meta.keyTag     = j.value("keyTag", "");
        meta.switchTile = j.value("switchTile", false);
        meta.switchTag  = j.value("switchTag", "");

        // ---------------------------------------------------------------------
        // Spawn pool
        // ---------------------------------------------------------------------
        meta.randomSpawnPool = j.value("randomSpawnPool", "");

        // ---------------------------------------------------------------------
        // Optional tags
        // ---------------------------------------------------------------------
        if (j.contains("tags") && j["tags"].is_array())
            meta.tags = j["tags"].get<std::vector<std::string>>();

        registry[id] = meta;
    }

    // -------------------------------------------------------------------------
    // Finalize (build dense index table)
    // -------------------------------------------------------------------------
    bool TileMetadataRegistry::Finalize()
    {
        if (registry.empty())
        {
            Log::Error("TileMetadataRegistry",
                       "Finalize() called with no registered entries.");
            return false;
        }

        // Determine max ID
        int maxId = 0;
        for (auto& [id, _] : registry)
            if (id > maxId) maxId = id;

        dense.clear();
        dense.resize(maxId + 1);

        // Fill dense table
        for (auto& [id, meta] : registry)
            dense[id] = meta;

        Log::Info("TileMetadataRegistry",
                  "Finalized %zu entries into dense table (0..%d).",
                  dense.size(), maxId);

        return true;
    }

    // -------------------------------------------------------------------------
    // Legacy map-style lookup
    // -------------------------------------------------------------------------
    const TileMetadata* TileMetadataRegistry::Get(int tileId)
    {
        auto it = registry.find(tileId);
        return (it == registry.end()) ? nullptr : &it->second;
    }

    // -------------------------------------------------------------------------
    // Dense index-based lookup
    // -------------------------------------------------------------------------
    bool TileMetadataRegistry::HasIndex(int index)
    {
        return index >= 0 && index < (int)dense.size();
    }

    const TileMetadata& TileMetadataRegistry::GetByIndex(int index)
    {
        return dense[index];
    }

    int TileMetadataRegistry::GetCount()
    {
        return (int)dense.size();
    }

    // -------------------------------------------------------------------------
    // Utility
    // -------------------------------------------------------------------------
    std::vector<int> TileMetadataRegistry::GetAllIds()
    {
        std::vector<int> ids;
        ids.reserve(registry.size());
        for (auto& [id, _] : registry)
            ids.push_back(id);
        return ids;
    }

    void TileMetadataRegistry::Clear()
    {
        registry.clear();
        dense.clear();
    }

} // namespace Game