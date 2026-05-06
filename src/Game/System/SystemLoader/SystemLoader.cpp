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
#include "Game/System/SystemLoader/LoadModelAsset.h"
#include "Game/System/SystemLoader/LoadTreasureRegistry.h"
#include "Game/System/SystemLoader/LoadInventoryItemDisplayRegistry.h"
#include "Game/System/SystemLoader/SaveWorldSnapshot.h"
#include "Game/System/SystemLoader/LoadWorldSnapshot.h"

#include "Engine/Audio/AudioManager.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/Rendering/FontSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

#include <filesystem>
#include <fstream>
#include <set>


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


        namespace
    {
        NewGameOptions MakeDefaultNewGameOptions()
        {
            NewGameOptions opts;
            opts.biomes = { "Forest" };
            opts.playerType = "Knight";
            opts.difficulty = "Normal";
            opts.worldSize = "Medium";
            opts.seed = 0;
            return opts;
        }

        bool IsAllowedValue(const std::string& value,
                            const std::set<std::string>& allowed)
        {
            return allowed.find(value) != allowed.end();
        }

        json NewGameOptionsToJson(const NewGameOptions& opts)
        {
            return json{
                { "biomes", opts.biomes },
                { "playerType", opts.playerType },
                { "difficulty", opts.difficulty },
                { "worldSize", opts.worldSize },
                { "seed", opts.seed }
            };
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
        // 0. New game options
        // ---------------------------------------------------------------------
        // Loads saved Create New World selections at startup.
        // If the file is missing or invalid, LoadNewGameOptions() returns defaults.
        cachedNewGameOptions = LoadNewGameOptions();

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
    // LoadNewGameOptions
    // -------------------------------------------------------------------------
    NewGameOptions SystemLoader::LoadNewGameOptions()
    {
        const NewGameOptions defaults = MakeDefaultNewGameOptions();
        NewGameOptions opts = defaults;

        const std::string path = JoinPath(dataRoot, "NewGameOptions.json");

        if (!std::filesystem::exists(path))
        {
            Log::Error("SystemLoader",
                       "NewGameOptions.json missing at '%s'. Using defaults.",
                       path.c_str());

            SaveNewGameOptions(defaults);
            return defaults;
        }

        try
        {
            std::ifstream file(path);
            if (!file.is_open())
            {
                Log::Error("SystemLoader",
                           "Could not open NewGameOptions.json at '%s'. Using defaults.",
                           path.c_str());
                return defaults;
            }

            json data;
            file >> data;

            if (!data.is_object())
            {
                Log::Error("SystemLoader",
                           "NewGameOptions.json root must be an object. Using defaults.");
                return defaults;
            }

            const std::set<std::string> allowedBiomes =
            {
                "Forest", "Dungeon", "Desert", "Cave"
            };

            const std::set<std::string> allowedPlayerTypes =
            {
                "Knight", "Rogue"
            };

            const std::set<std::string> allowedDifficulties =
            {
                "Easy", "Normal", "Hard", "Nightmare"
            };

            const std::set<std::string> allowedWorldSizes =
            {
                "Small", "Medium", "Large"
            };

            // Validate biomes.
            // Keeps at least one safe biome so world generation never receives an empty list.
            if (data.contains("biomes") && data["biomes"].is_array())
            {
                opts.biomes.clear();

                for (const auto& biomeValue : data["biomes"])
                {
                    if (!biomeValue.is_string())
                        continue;

                    const std::string biome = biomeValue.get<std::string>();
                    if (IsAllowedValue(biome, allowedBiomes))
                    {
                        opts.biomes.push_back(biome);
                    }
                    else
                    {
                        Log::Error("SystemLoader",
                                   "Invalid biome '%s' in NewGameOptions.json. Ignoring.",
                                   biome.c_str());
                    }
                }

                if (opts.biomes.empty())
                {
                    opts.biomes = defaults.biomes;
                }
            }

            // Validate player type.
            if (data.contains("playerType") && data["playerType"].is_string())
            {
                const std::string value = data["playerType"].get<std::string>();
                if (IsAllowedValue(value, allowedPlayerTypes))
                    opts.playerType = value;
                else
                    Log::Error("SystemLoader", "Invalid playerType '%s'. Using default.", value.c_str());
            }

            // Validate difficulty.
            if (data.contains("difficulty") && data["difficulty"].is_string())
            {
                const std::string value = data["difficulty"].get<std::string>();
                if (IsAllowedValue(value, allowedDifficulties))
                    opts.difficulty = value;
                else
                    Log::Error("SystemLoader", "Invalid difficulty '%s'. Using default.", value.c_str());
            }

            // Validate world size.
            if (data.contains("worldSize") && data["worldSize"].is_string())
            {
                const std::string value = data["worldSize"].get<std::string>();
                if (IsAllowedValue(value, allowedWorldSizes))
                    opts.worldSize = value;
                else
                    Log::Error("SystemLoader", "Invalid worldSize '%s'. Using default.", value.c_str());
            }

            // Validate seed.
            // seed = 0 is valid and means auto-generate.
            if (data.contains("seed") && data["seed"].is_number_integer())
            {
                opts.seed = data["seed"].get<int>();
                if (opts.seed < 0)
                {
                    Log::Error("SystemLoader",
                               "Invalid negative seed '%d'. Using default seed 0.",
                               opts.seed);
                    opts.seed = defaults.seed;
                }
            }

            return opts;
        }
        catch (const std::exception& e)
        {
            Log::Error("SystemLoader",
                       "Malformed NewGameOptions.json at '%s': %s. Using defaults.",
                       path.c_str(),
                       e.what());

            return defaults;
        }
    }

    // -------------------------------------------------------------------------
    // SaveNewGameOptions
    // -------------------------------------------------------------------------
    void SystemLoader::SaveNewGameOptions(const NewGameOptions& opts)
    {
        const std::string path = JoinPath(dataRoot, "NewGameOptions.json");

        try
        {
            std::filesystem::create_directories(GetDirectory(path));

            std::ofstream file(path, std::ios::trunc);
            if (!file.is_open())
            {
                Log::Error("SystemLoader",
                           "Could not write NewGameOptions.json at '%s'.",
                           path.c_str());
                return;
            }

            file << NewGameOptionsToJson(opts).dump(4);
            file << '\n';

            cachedNewGameOptions = opts;

            Log::Info("SystemLoader",
                      "Saved NewGameOptions.json to '%s'.",
                      path.c_str());
        }
        catch (const std::exception& e)
        {
            Log::Error("SystemLoader",
                       "Failed to save NewGameOptions.json at '%s': %s",
                       path.c_str(),
                       e.what());
        }
    }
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

    // -------------------------------------------------------------------------
    // SaveWorldSnapshot
    // -------------------------------------------------------------------------
    // Writes a fully-built JSON world snapshot to the saves directory.
    // SystemLoader resolves the absolute saves path; SaveWorldSnapshot helper
    // performs the actual I/O.
    // -------------------------------------------------------------------------
    bool SystemLoader::SaveWorldSnapshot(const std::string& filename, const json& root)
    {
        const std::string savesDir = GetProjectPath("src/Assets/Saves");
        return Game::SaveWorldSnapshot(savesDir, filename, root);
    }

    // -------------------------------------------------------------------------
    // LoadWorldSnapshot
    // -------------------------------------------------------------------------
    // Reads and parses a save file from the saves directory.
    // JSON deserialization into game types is performed by the caller.
    // -------------------------------------------------------------------------
    bool SystemLoader::LoadWorldSnapshot(const std::string& filename, json& outRoot)
    {
        const std::string savesDir = GetProjectPath("src/Assets/Saves");
        return Game::LoadWorldSnapshot(savesDir, filename, outRoot);
    }

    // -------------------------------------------------------------------------
    // ListSaveFiles
    // -------------------------------------------------------------------------
    std::vector<std::string> SystemLoader::ListSaveFiles()
    {
        const std::string savesDir = GetProjectPath("src/Assets/Saves");
        return Game::ListSaveFiles(savesDir);
    }

    // -------------------------------------------------------------------------
    // DeleteSaveFile
    // -------------------------------------------------------------------------
    bool SystemLoader::DeleteSaveFile(const std::string& filename)
    {
        const std::string savesDir = GetProjectPath("src/Assets/Saves");
        return Game::DeleteSaveFile(savesDir, filename);
    }

    bool SystemLoader::LoadModelAsset(const std::string& modelPath, ModelAsset& outModel) const
    {
        const std::string resolvedPath = GetProjectPath(modelPath);
        return Game::LoadModelAsset(resolvedPath, outModel);
    }

} // namespace Game
