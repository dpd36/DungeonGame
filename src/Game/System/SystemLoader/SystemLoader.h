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
 *   • Load SceneLayerSchema.json (unified layer registry)
 *   • Load EntityDataIndex.json
 *   • Load entityConfig JSON templates
 *   • Load sprite metadata + textures
 *   • Load audio registry + audio files (SFX + Music)
 *   • Load debug configuration
 *   • Load engine/game fonts (NEW)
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
 *   • SDL_mixer backend loading (handled by LoadAudioResources)
 *
 * FONT LOADING (NEW)
 * ------------------
 * Fonts are engine assets and must be loaded by SystemLoader.
 *
 *   - SystemLoader resolves the absolute <assetsRoot>/Fonts/ directory.
 *   - LoadSystemFonts performs all file I/O and loads fonts into FontSystem.
 *   - RendererSystem owns FontSystem.
 *   - UIManager auto‑initializes UITextCache once RendererSystem is injected.
 *
 * This ensures:
 *   • No UI subsystem performs file I/O
 *   • GameControlLoop does NOT load fonts
 *   • FontSystem is fully populated before any UIScreen renders text
 *
 * ============================================================================
 */

#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>

#include "Game/System/SystemLoader/LoadBackdrops.h"
#include "Game/System/SystemLoader/LoadEntityDataIndex.h"
#include "Game/System/SystemLoader/LoadEntityTemplates.h"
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
    struct ChunkTemplate;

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
        // Saving operations (SystemLoader is the only subsystem allowed to write)
        // ---------------------------------------------------------------------
        bool SaveSettings(const std::string& path, const json& settings);
        bool SaveChunk(const std::string& path, const ChunkTemplate& chunk);
        bool SaveBiomeRules(const std::string& path, const json& biomeRules);

        bool SaveEntityTemplate(int id, const json& data);
        bool SaveEntityDataEntry(const EntityDataEntry& entry);

        // ---------------------------------------------------------------------
        // Runtime entity definition loading
        // ---------------------------------------------------------------------
        void LoadEntityDefinition(int fullId);
        void SetPlayerEntityId(int fullId);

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
