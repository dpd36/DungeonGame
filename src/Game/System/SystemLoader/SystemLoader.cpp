/**
 * ============================================================================
 * @file SystemLoader.cpp
 * @brief Centralized orchestrator for all engine/game data loading.
 *
 * OVERVIEW
 * --------
 * SystemLoader initializes all engine data systems in deterministic order.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - SystemLoader orchestrates loading but does NOT parse subsystem JSON.
 * - Loader modules perform all file I/O and JSON parsing.
 * - SystemLoader resolves ONLY root directories to absolute paths.
 * - Loader modules receive absolute paths only.
 * - No gameplay subsystem performs file I/O.
 *
 * LAYER REGISTRY INTEGRATION
 * --------------------------
 * - SceneLayerSchema.json is loaded once via LoadSceneLayers.
 * - The resulting LayerRegistry is stored as a static instance on SystemLoader.
 * - Subsystems (TileRenderer, RendererSystem, etc.) access it via
 *   SystemLoader::GetLayerRegistry(), ensuring a single source of truth for
 *   layer ordering and semantics.
 *
 * FONT LOADING (NEW)
 * ------------------
 * - Fonts are engine assets and must be loaded by SystemLoader.
 * - LoadSystemFonts receives the resolved absolute assets root.
 * - GameControlLoop no longer loads fonts directly.
 * - UI systems (UITextCache, UIScreens) rely on FontSystem being populated
 *   BEFORE any UI rendering occurs.
 *
 * AUDIO INTEGRATION
 * -----------------
 * - AudioRegistry.json is loaded via LoadAudioResources (step 8).
 * - LoadAudioResources parses the JSON, loads SDL_mixer handles, and
 *   registers them into AudioManager.
 * - SystemLoader passes absolute paths for both the registry JSON and the
 *   Audio files base directory. All SDL_mixer interaction is confined to
 *   LoadAudioResources — SystemLoader has no knowledge of SDL_mixer.
 *
 * ============================================================================
 */

#include "SystemLoader.h"

// Loader modules
#include "Game/System/SystemLoader/LoadTileMetadata.h"
#include "Game/System/SystemLoader/LoadBiomeSpawnRules.h"
#include "Game/System/SystemLoader/LoadChunkRegistry.h"
#include "Game/System/SystemLoader/LoadSpriteData.h"
#include "Game/System/SystemLoader/LoadDebugConfig.h"
#include "Game/System/SystemLoader/LoadEntityDataIndex.h"
#include "Game/System/SystemLoader/LoadEntityTemplates.h"
#include "Game/System/SystemLoader/LoadSceneLayers.h"
#include "Game/System/SystemLoader/LoadSystemFonts.h"
#include "Game/System/SystemLoader/LoadBackdrops.h"
#include "Game/System/SystemLoader/LoadAudioResources.h"
#include "Game/System/SystemLoader/LoadTreasureRegistry.h"
#include "Game/System/SystemLoader/LoadInventoryItemDisplayRegistry.h"

#include "Engine/Audio/AudioManager.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/Rendering/FontSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

#include <filesystem>

using json = nlohmann::json;

namespace Game
{
    namespace
    {
        int GetBaseEntityId(int id)
        {
            return (id / 100) * 100;
        }
    }

    // -------------------------------------------------------------------------
    // Static registry instances
    // -------------------------------------------------------------------------
    LayerRegistry SystemLoader::layerRegistry{};

    // -------------------------------------------------------------------------
    // Constructor
    // -------------------------------------------------------------------------
    SystemLoader::SystemLoader(Game::TextureManager& textureManager)
        : textureManager(textureManager)
    {
    }

    // -------------------------------------------------------------------------
    // GetEntityTemplate
    // -------------------------------------------------------------------------
    const json* SystemLoader::GetEntityTemplate(int id) const
    {
        auto it = entityTemplates.find(id);
        if (it != entityTemplates.end())
            return &it->second;

        const int baseId = GetBaseEntityId(id);
        if (baseId == id)
            return nullptr;

        it = entityTemplates.find(baseId);
        return (it != entityTemplates.end()) ? &it->second : nullptr;
    }

    // -------------------------------------------------------------------------
    // Initialize
    // -------------------------------------------------------------------------
    bool SystemLoader::Initialize(const std::string& metadataFileRoot,
                              Game::AudioManager& audioManager)
    {
        Log::Info("SystemLoader", "Initializing asset systems…");

        //
        // Resolve all root directories to absolute paths.
        //
        metadataRoot    = GetProjectPath(metadataFileRoot);     // e.g. "src/Assets"
        dataRoot        = JoinPath(metadataRoot, "Data");
        debugRoot       = JoinPath(metadataRoot, "Debug");
        registryRoot    = JoinPath(metadataRoot, "Data/Registries");
        layerSchemaRoot = JoinPath(dataRoot, "SceneLayerSchema.json");
        backdropRegistryRoot = JoinPath(dataRoot, "BackdropRegistry.json");

        // ---------------------------------------------------------------------
        // 1. Tile metadata
        // ---------------------------------------------------------------------
        if (!LoadTileMetadata(dataRoot))
        {
            Log::Error("SystemLoader",
                       "Failed to load tile metadata from '%s'",
                       dataRoot.c_str());
            return false;
        }

        // ---------------------------------------------------------------------
        // 2. Biome spawn rules
        // ---------------------------------------------------------------------
        if (!LoadBiomeSpawnRules(dataRoot))
        {
            Log::Error("SystemLoader",
                       "Failed to load biome spawn rules from '%s'",
                       dataRoot.c_str());
            return false;
        }

        // ---------------------------------------------------------------------
        // 2b. Treasure drop rules
        // ---------------------------------------------------------------------
        if (!LoadTreasureRegistry(dataRoot))
        {
            Log::Error("SystemLoader",
                    "Failed to load treasure registry from '%s'",
                    dataRoot.c_str());
            return false;
        }

        // ---------------------------------------------------------------------
        // 2c. Inventory item display metadata
        // ---------------------------------------------------------------------
        if (!LoadInventoryItemDisplayRegistry(dataRoot))
        {
            Log::Error("SystemLoader",
                    "Failed to load inventory item display registry from '%s'",
                    dataRoot.c_str());
            return false;
        }

        // ---------------------------------------------------------------------
        // 3. Chunk system (registry + templates)
        // ---------------------------------------------------------------------
        if (!LoadChunkRegistry(registryRoot, textureManager))
        {
            Log::Error("SystemLoader",
                       "Failed to load chunk system");
            return false;
        }

        // ---------------------------------------------------------------------
        // 4. Backdrop registry
        // ---------------------------------------------------------------------
        if (!LoadBackdrops::Load(backdropRegistryRoot, textureManager))
        {
            Log::Error("SystemLoader",
                       "Failed to load backdrop registry from '%s'",
                       backdropRegistryRoot.c_str());
            return false;
        }

        // ---------------------------------------------------------------------
        // 4. Load SceneLayerSchema.json (unified layer definitions)
        // ---------------------------------------------------------------------
        try
        {
            layerRegistry = LoadSceneLayers::Load(layerSchemaRoot);
        }
        catch (const std::exception& e)
        {
            Log::Error("SystemLoader",
                       "Failed to load SceneLayerSchema.json: %s",
                       e.what());
            return false;
        }

        // ---------------------------------------------------------------------
        // 5. Load unified EntityDataIndex.json
        // ---------------------------------------------------------------------
        const std::string entityIndexPath = JoinPath(dataRoot, "EntityDataIndex.json");

        if (!entityIndex.Load(entityIndexPath))
        {
            Log::Error("SystemLoader",
                       "Failed to load EntityDataIndex.json from '%s'",
                       entityIndexPath.c_str());
            return false;
        }

        // TODO: EntityDataIndex::GetAll() returns const& — casting away const
        //       to resolve paths here is fragile. Proper fix: add a
        //       ResolveAllPaths(basePath) method to EntityDataIndex, or have
        //       the loader resolve paths before returning.
        for (auto& [id, entry] :
             const_cast<std::unordered_map<int, EntityDataEntry>&>(entityIndex.GetAll()))
        {
            entry.entityConfig   = GetProjectPath(entry.entityConfig);
            entry.spriteMetadata = GetProjectPath(entry.spriteMetadata);
            entry.textureRoot    = GetProjectPath(entry.textureRoot);
        }

        // ---------------------------------------------------------------------
        // 6. Load entityConfig JSON templates
        // ---------------------------------------------------------------------
        if (!LoadEntityTemplates(entityIndex, entityTemplates))
        {
            Log::Error("SystemLoader",
                       "Failed to load entity templates from EntityDataIndex.json");
            return false;
        }

        // ---------------------------------------------------------------------
        // 7. Load sprite metadata + textures
        // ---------------------------------------------------------------------
        for (const auto& [id, entry] : entityIndex.GetAll())
        {
            if (!std::filesystem::exists(entry.spriteMetadata))
            {
                Log::Error("SystemLoader",
                           "Sprite metadata file does not exist for entity ID %d: %s",
                           id, entry.spriteMetadata.c_str());
                return false;
            }

            if (!LoadSpriteData(id,
                                entry.textureRoot,
                                entry.spriteMetadata,
                                textureManager))
            {
                Log::Error("SystemLoader",
                           "Failed loading sprite data for entity ID %d",
                           id);
                return false;
            }
        }

        // ---------------------------------------------------------------------
        // 8. Load audio resources (registry + SDL_mixer handles)
        // ---------------------------------------------------------------------
        {
            const std::string audioRegistryPath = JoinPath(registryRoot, "AudioRegistry.json");
            const std::string audioFilesBaseDir = JoinPath(metadataRoot, "Audio");
            if (!LoadAudioResources(audioRegistryPath, audioFilesBaseDir, audioManager))
            {
                Log::Error("SystemLoader",
                        "Failed to load audio resources from '%s' and '%s'",
                        audioRegistryPath.c_str(),
                        audioFilesBaseDir.c_str());
                return false;
            }
        }

        // ---------------------------------------------------------------------
        // 9. Debug configuration
        // ---------------------------------------------------------------------
        if (!LoadDebugConfig(debugRoot))
        {
            Log::Error("SystemLoader",
                       "Failed to load debug configuration from '%s'",
                       debugRoot.c_str());
            return false;
        }

        Log::Info("SystemLoader", "All systems loaded successfully.");
        return true;
    }

    // -------------------------------------------------------------------------
    // LoadFonts (NEW)
    // -------------------------------------------------------------------------
    // Loads all engine/game fonts using the resolved metadataRoot.
    //
    // Fonts live under:
    //     <metadataRoot>/Fonts/
    //
    // This keeps font loading consistent with all other asset loading rules:
    // - SystemLoader resolves absolute paths.
    // - Loader modules perform actual I/O.
    // - No gameplay subsystem performs file I/O.
    //
    // Must be called AFTER Initialize(), from a place that owns FontSystem
    // (typically the renderer bootstrap).
    // -------------------------------------------------------------------------
    bool SystemLoader::LoadFonts(Engine::FontSystem& fontSystem)
    {
        // EXACTLY like every other loader: SystemLoader resolves the root.
        const std::string fontsRoot = JoinPath(metadataRoot, "Fonts");

        return LoadSystemFonts::Load(fontsRoot, fontSystem);
    }

    // -------------------------------------------------------------------------
    // GetLayerRegistry (static)
    // -------------------------------------------------------------------------
    const LayerRegistry& SystemLoader::GetLayerRegistry()
    {
        return layerRegistry;
    }

} // namespace Game
