#pragma once

/**
 * ============================================================================
 * @file SystemLoader.h
 * @brief Central orchestrator for all engine/game data loading.
 *
 * OVERVIEW
 * --------
 * SystemLoader performs deterministic, ordered initialization of all
 * game‑wide data systems. It is the ONLY subsystem permitted to perform
 * file I/O. Loader modules perform all JSON parsing and data construction.
 *
 * SystemLoader resolves ONLY root directories to absolute paths and then
 * delegates all loading to subsystem loader modules.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Resolve root asset directories to absolute paths
 *   • Load tile metadata
 *   • Load biome spawn rules
 *   • Load chunk system (registry + templates) via LoadChunkRegistry
 *   • Load EntityDataIndex.json
 *   • Load entityConfig JSON templates
 *   • Load sprite metadata + textures
 *   • Load debug configuration
 *   • Save entity templates and metadata
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • JSON parsing for subsystems
 *   • Chunk registry parsing
 *   • Chunk template loading
 *   • Entity instantiation
 *   • Runtime file access
 *   • SpriteSheet construction
 *
 * ============================================================================
 */

#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>

#include "Game/System/SystemLoader/LoadEntityDataIndex.h"
#include "Game/System/SystemLoader/LoadEntityTemplates.h"
#include "Game/System/SystemLoader/LoadSceneLayers.h"
#include "Game/System/EntityDataEntry.h"

namespace Game
{
    using json = nlohmann::json;

    class TextureManager;
    struct ChunkTemplate;

    class SystemLoader
    {
    public:
        explicit SystemLoader(TextureManager& textureManager);

        /**
         * @brief Perform full engine data initialization.
         * @param assetsRoot Root directory of the game's asset folder.
         */
        bool Initialize(const std::string& assetsRoot);

        // Saving operations (SystemLoader is the only subsystem allowed to write files)
        bool SaveSettings(const std::string& path, const json& settings);
        bool SaveChunk(const std::string& path, const ChunkTemplate& chunk);
        bool SaveBiomeRules(const std::string& path, const json& biomeRules);

        bool SaveEntityTemplate(int id, const json& data);
        bool SaveEntityDataEntry(const EntityDataEntry& entry);

        // Entity definition loading (runtime)
        void LoadEntityDefinition(int fullId);
        void SetPlayerEntityId(int fullId);

        // Unified entity registry
        EntityDataIndex entityIndex;

        // Access to preloaded entity templates
        const json* GetEntityTemplate(int id) const;

        const EntityDataIndex& GetEntityDataIndex() const { return entityIndex; }

        static const LayerRegistry& GetLayerRegistry();

    private:
        TextureManager& textureManager;
        static LayerRegistry layerRegistry;

        // Root directories (absolute paths)
        std::string metadataRoot;
        std::string dataRoot;
        std::string debugRoot;
        std::string registryRoot;
        std::string layerSchemaRoot;
        
        // Preloaded entityConfig JSON templates
        std::unordered_map<int, json> entityTemplates;
    };
} // namespace Game
