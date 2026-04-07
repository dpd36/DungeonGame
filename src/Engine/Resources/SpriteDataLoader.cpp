/**
 * ============================================================================
 * @file SpriteDataLoader.cpp
 * @brief Converts parsed JSON sprite metadata into SpriteSheet objects.
 *
 * OVERVIEW
 * --------
 * SpriteDataLoader performs ZERO file I/O and ZERO path resolution.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - SystemLoader is the ONLY subsystem that:
 *      • Loads JSON files
 *      • Resolves project‑relative paths to absolute paths
 *      • Determines the absolute textureRoot directory
 *
 * - SpriteDataLoader:
 *      • Consumes parsed JSON provided by SystemLoader
 *      • Loads textures via TextureManager (cached)
 *      • Constructs SpriteSheet objects
 *      • Returns them to SystemLoader for registration in SpriteSheetCache
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 * - Does NOT read JSON files
 * - Does NOT write JSON files
 * - Does NOT resolve paths
 * - Does NOT register sheets globally
 * - Does NOT own texture memory
 *
 * ============================================================================
 */

#include "Engine/Resources/SpriteDataLoader.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Rendering/SpriteSheet.h"
#include "Engine/Paths.h"

using json = nlohmann::json;

namespace Game
{

// ============================================================================
// PUBLIC API: Set prefix for unique texture IDs
// ============================================================================
void SpriteDataLoader::SetIDPrefix(const std::string& prefix)
{
    m_idPrefix = prefix;
}

std::unordered_map<std::string, SpriteSheet>
SpriteDataLoader::LoadSpriteData(const json& root)
{
    //
    // Validate top-level structure
    //
    if (!root.contains("animations") || !root["animations"].is_object())
    {
        Log::Error("SpriteDataLoader",
                   "Missing or invalid 'animations' object in sprite metadata");
        throw std::runtime_error("SpriteDataLoader: Missing 'animations'");
    }

    const json& anims = root["animations"];
    std::unordered_map<std::string, SpriteSheet> result;

    //
    // Process each animation entry
    //
    for (auto& [animName, animData] : anims.items())
    {
        static const char* REQUIRED[] = {
            "texture", "spriteWidth", "spriteHeight",
            "frames", "speed", "loop"
        };

        //
        // Validate required fields
        //
        for (const char* key : REQUIRED)
        {
            if (!animData.contains(key))
            {
                Log::Error("SpriteDataLoader",
                           "Animation '%s' missing field '%s'",
                           animName.c_str(), key);

                throw std::runtime_error(
                    "SpriteDataLoader: Missing field '" +
                    std::string(key) + "' in animation '" + animName + "'"
                );
            }
        }

        //
        // Extract metadata
        //
        std::string textureFile = animData["texture"];
        int spriteWidth         = animData["spriteWidth"];
        int spriteHeight        = animData["spriteHeight"];
        float speed             = animData["speed"];
        bool loop               = animData["loop"];

        //
        // SystemLoader provides m_root as an ABSOLUTE texture directory.
        // SpriteDataLoader must NOT reconstruct or guess paths.
        //
        const std::string fullPath = JoinPath(m_root, textureFile);

        //
        // UNIQUE TEXTURE ID:
        //   m_idPrefix is set by LoadSpriteData.cpp to "<entityID>_"
        //   animName is the logical animation name ("idle_south")
        //
        //   Example:
        //      m_idPrefix = "1030000_"
        //      animName   = "idle_south"
        //
        //   → textureID = "1030000_idle_south"
        //
        const std::string textureID = m_idPrefix + animName;

        //
        // Load texture (cached by TextureManager)
        //
        SDL_Texture* texture =
            m_textureManager->LoadTexture(textureID, fullPath);

        if (!texture)
        {
            Log::Error("SpriteDataLoader",
                       "Failed to load texture: %s", fullPath.c_str());

            throw std::runtime_error(
                "SpriteDataLoader: Failed to load texture: " + fullPath
            );
        }

        //
        // Construct SpriteSheet
        //
        SpriteSheet sheet;
        sheet.texture     = texture;
        sheet.frameWidth  = spriteWidth;
        sheet.frameHeight = spriteHeight;
        sheet.speed       = speed;
        sheet.loop        = loop;

        for (auto& f : animData["frames"])
            sheet.frames.push_back(f);

        //
        // Store sheet under the logical animation name
        // (LoadSpriteData.cpp will map logicalName → uniqueName)
        //
        result.emplace(animName, sheet);
    }

    Log::Info("SpriteDataLoader",
              "Loaded %zu animations", result.size());

    return result;
}

} // namespace Game
