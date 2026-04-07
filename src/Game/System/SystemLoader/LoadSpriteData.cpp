/**
 * ============================================================================
 * @file LoadSpriteData.cpp
 * @brief Loads sprite metadata JSON and registers SpriteSheets.
 *
 * OVERVIEW
 * --------
 * This loader receives ONLY absolute paths from SystemLoader. It performs no
 * path reconstruction and never calls GetProjectPath(). All file I/O is done
 * using the absolute paths provided by SystemLoader.
 *
 * DATA INVARIANTS
 * ---------------
 * - textureRoot:   absolute path to the directory containing textures
 * - metadataPath:  absolute path to the sprite metadata JSON file
 *
 * Sprite metadata JSON describes animation frames, pivot points, and sheet
 * definitions. SpriteDataLoader consumes parsed JSON and produces SpriteSheet
 * objects, which are registered globally in SpriteSheetCache.
 *
 * This module is ALSO responsible for grouping SpriteSheets by ENTITY ID.
 * SystemLoader is only a conductor; grouping belongs here because this loader
 * has:
 *   • the metadataPath
 *   • the parsed JSON
 *   • the SpriteSheet objects
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadSpriteData.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Resources/SpriteDataLoader.h"
#include "Engine/Rendering/SpriteSheetCache.h"
#include "Engine/Paths.h"

namespace Game
{

// ============================================================================
// GLOBAL: entityID → (animationName → sheetName)
// ============================================================================
static std::unordered_map<int,
    std::unordered_map<std::string, std::string>> s_entitySheets;


// ============================================================================
// PUBLIC: Retrieve grouped sheets for an entity
// ============================================================================
const std::unordered_map<std::string, std::string>&
GetSheetsForEntity(int entityID)
{
    static const std::unordered_map<std::string, std::string> empty;

    auto it = s_entitySheets.find(entityID);
    return (it != s_entitySheets.end()) ? it->second : empty;
}


// ============================================================================
// MAIN LOADER
// ============================================================================
bool LoadSpriteData(int entityID,
                    const std::string& textureRoot,
                    const std::string& metadataPath,
                    TextureManager& textureManager)
{
    if (!FileSystem::Exists(metadataPath))
    {
        Log::Error("LoadSpriteData",
                   "Sprite metadata file not found: %s",
                   metadataPath.c_str());
        return false;
    }

    json spriteJson = LoadJsonFile(metadataPath);

    SpriteDataLoader loader(&textureManager, textureRoot);

    // =========================================================================
    // CRITICAL: Assign unique texture ID prefix for this entity
    // =========================================================================
    loader.SetIDPrefix(std::to_string(entityID) + "_");

    try
    {
        auto sheets = loader.LoadSpriteData(spriteJson);

        for (auto& [sheetName, sheet] : sheets)
        {
            // Logical animation name (from JSON)
            const std::string logicalName = sheetName;

            // Unique sheet name (entityID + "_" + animationName)
            const std::string uniqueName =
                std::to_string(entityID) + "_" + sheetName;

            // Register globally using the unique name
            SpriteSheetCache::Register(uniqueName, sheet);

            // Store mapping: logical animation name → unique sheet name
            s_entitySheets[entityID][logicalName] = uniqueName;

            Log::Info("LoadSpriteData",
                      "Registered sprite sheet '%s' (unique '%s') for entity %d from %s",
                      logicalName.c_str(),
                      uniqueName.c_str(),
                      entityID,
                      metadataPath.c_str());
        }
    }
    catch (const std::exception& e)
    {
        Log::Error("LoadSpriteData",
                   "Failed to load sprite data '%s': %s",
                   metadataPath.c_str(),
                   e.what());
        return false;
    }

    return true;
}

} // namespace Game
