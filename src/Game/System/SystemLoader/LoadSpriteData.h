#pragma once

#include <string>
#include <unordered_map>

namespace Game
{
    class TextureManager;

    /**
     * ============================================================================
     * @file LoadSpriteData.h
     * @brief Loads sprite metadata JSON and registers SpriteSheets.
     *
     * OVERVIEW
     * --------
     * LoadSpriteData performs all sprite metadata loading for a single entity.
     * It receives ONLY absolute paths from SystemLoader and performs no path
     * reconstruction. All file I/O happens here.
     *
     * RESPONSIBILITIES
     * ----------------
     * • Load sprite metadata JSON
     * • Load textures referenced by metadata
     * • Construct SpriteSheet objects
     * • Register SpriteSheets globally in SpriteSheetCache
     * • Group SpriteSheets by ENTITY ID for EntityLoader auto‑binding
     *
     * NOT RESPONSIBLE FOR
     * --------------------
     * • ECS construction (EntityLoader)
     * • Path resolution (SystemLoader)
     * • Animation playback (AnimationSystem)
     *
     * ============================================================================
     */

    /**
     * @brief Loads sprite metadata + textures for a single entity.
     *
     * @param textureRoot   Directory containing PNG textures for this entity.
     * @param metadataPath  Full path to the sprite metadata JSON file.
     * @param textureManager Reference to the engine's TextureManager.
     *
     * @return true on success, false on failure.
     */
    bool LoadSpriteData(int entityID,
                        const std::string& textureRoot,
                        const std::string& metadataPath,
                        TextureManager& textureManager);

    /**
     * @brief Retrieve all SpriteSheet names associated with an entity ID.
     *
     * Returned map: animationName → sheetName
     *
     * Used by EntityLoader to auto‑bind animations when the entity JSON does
     * not explicitly list them.
     *
     * @param entityID Unique numeric ID of the entity.
     * @return Map of animationName → sheetName (empty if none exist).
     */
    const std::unordered_map<std::string, std::string>&
    GetSheetsForEntity(int entityID);

} // namespace Game
