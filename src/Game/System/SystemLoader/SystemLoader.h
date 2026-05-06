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
 * delegates all loading and saving to subsystem helper modules.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Resolve root asset directories to absolute paths
 *   • Orchestrate initialization: tiles → biomes → chunks → entities → audio
 *   • Load engine/game fonts via LoadSystemFonts
 *   • Expose loaded data to callers (entity index, templates, layer registry)
 *   • Delegate world snapshot save/load to SaveWorldSnapshot / LoadWorldSnapshot
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • JSON parsing (subsystem helpers do this)
 *   • Chunk registry parsing (LoadChunkRegistry)
 *   • Entity instantiation
 *   • Runtime file access outside initialization
 *   • SpriteSheet construction
 *   • SDL_mixer backend loading (LoadAudioResources)
 *
 * HELPER MODULES
 * --------------
 * Each responsibility below is owned by a dedicated Load* or Save* helper:
 *
 *   LoadTileMetadata          — tile metadata
 *   LoadBiomeSpawnRules       — biome spawn probabilities
 *   LoadChunkRegistry         — chunk registry + templates
 *   LoadBackdrops             — backdrop stack definitions
 *   LoadSceneLayers           — SceneLayerSchema.json → LayerRegistry
 *   LoadEntityDataIndex       — EntityDataIndex.json → EntityDataIndex
 *   LoadEntityTemplates       — entityConfig JSON → id → json map
 *   LoadSpriteData            — sprite metadata + textures
 *   LoadAudioResources        — AudioRegistry.json + SDL_mixer handles
 *   LoadDebugConfig           — debug.json
 *   LoadSystemFonts           — engine/game fonts → FontSystem
 *   LoadTreasureRegistry      — treasure drop tables
 *   LoadInventoryItemDisplayRegistry — inventory display metadata
 *   SaveWorldSnapshot         — runtime save file writes
 *   LoadWorldSnapshot         — runtime save file reads
 *   SaveEntityData            — entity template / EntityDataIndex writes
 *
 * ============================================================================
 */

#include <string>
#include <unordered_map>
#include <vector>
#include <nlohmann/json.hpp>

#include "Engine/Resources/ModelAsset.h"
#include "Game/System/SystemLoader/LoadEntityDataIndex.h"
#include "Game/System/SystemLoader/LoadSceneLayers.h"
#include "Game/System/EntityDataEntry.h"
#include "Game/System/NewGameOptions.h"

namespace Engine
{
    class FontSystem;
}

namespace Game
{
    using json = nlohmann::json;

    class TextureManager;
    class AudioManager;

    class SystemLoader
    {
    public:
        explicit SystemLoader(TextureManager& textureManager);

        /**
         * @brief Perform full engine data initialization.
         * @param assetsRoot Root directory of the game's asset folder.
         *
         * Example:
         *     Initialize("src/Assets");
         *
         * This resolves:
         *     metadataRoot = <absolute>/src/Assets
         *     dataRoot     = <metadataRoot>/Data
         *     debugRoot    = <metadataRoot>/Debug
         *     registryRoot = <metadataRoot>/Data/Registries
         */
        bool Initialize(const std::string& assetsRoot,
                        Game::AudioManager& audioManager);

        /**
         * @brief Load all engine/game fonts into FontSystem.
         *
         * Must be called AFTER Initialize(), from a place that owns FontSystem
         * (typically the renderer bootstrap).
         *
         * Fonts live under:
         *     <metadataRoot>/Fonts/
         *
         * @param fontSystem Reference to the global FontSystem instance.
         * @return true if all fonts loaded successfully.
         */
        bool LoadFonts(Engine::FontSystem& fontSystem);
                /**
         * Loads NewGameOptions.json from Assets/Data.
         * Missing or invalid data is replaced with safe defaults.
         */
        NewGameOptions LoadNewGameOptions();

        /**
         * Saves the latest New Game UI selections to Assets/Data/NewGameOptions.json.
         * SystemLoader owns this JSON write to keep file I/O centralized.
         */
        void SaveNewGameOptions(const NewGameOptions& opts);

        /**
         * Returns the options loaded during startup.
         */
        const NewGameOptions& GetCachedNewGameOptions() const { return cachedNewGameOptions; }

        // ---------------------------------------------------------------------
        // World snapshot save/load (runtime save files)
        // SystemLoader is the ONLY subsystem permitted to perform save file I/O.
        // ---------------------------------------------------------------------

        /**
         * @brief Serialize and write a world snapshot to the saves directory.
         * @param filename Target file name (with or without .json extension).
         * @param root     Fully-built JSON snapshot to write.
         * @return true on success.
         */
        bool SaveWorldSnapshot(const std::string& filename, const json& root);

        /**
         * @brief Read and parse a world snapshot from the saves directory.
         * @param filename Source file name (basename, e.g. "slot1.json").
         * @param outRoot  Populated with the raw JSON root on success.
         * @return true on success.
         */
        bool LoadWorldSnapshot(const std::string& filename, json& outRoot);

        /**
         * @brief List all .json save files in the saves directory.
         * @return Sorted list of basenames (e.g. {"slot1.json", "slot2.json"}).
         */
        std::vector<std::string> ListSaveFiles();

        /**
         * @brief Delete a named save file from the saves directory.
         * @param filename Basename to delete (e.g. "slot1.json").
         * @return true if removed successfully.
         */
        bool DeleteSaveFile(const std::string& filename);

        /**
         * @brief Load a GLB model into CPU-side runtime structures.
         * @param modelPath Project-relative or absolute path to a .glb file.
         * @param outModel  Populated on success.
         * @return true on success.
         */
        bool LoadModelAsset(const std::string& modelPath, ModelAsset& outModel) const;

        // ---------------------------------------------------------------------
        // Entity data access
        // ---------------------------------------------------------------------

        // Unified entity registry
        EntityDataIndex entityIndex;

        // Access to preloaded entity templates
        const json* GetEntityTemplate(int id) const;

        const EntityDataIndex& GetEntityDataIndex() const { return entityIndex; }

        // Unified layer registry (SceneLayerSchema.json)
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
        std::string backdropRegistryRoot;
        // Cached at startup so the New Game screen can start from saved/default values.
        NewGameOptions cachedNewGameOptions;

        // Preloaded entityConfig JSON templates
        std::unordered_map<int, json> entityTemplates;

    };
} // namespace Game
