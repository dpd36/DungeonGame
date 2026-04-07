#pragma once

#include <unordered_map>
#include <string>
#include "Engine/Rendering/SpriteSheet.h"

/**
 * ============================================================================
 * @file SpriteSheetCache.h
 * @brief Global registry for all SpriteSheet objects loaded at startup.
 *
 * OVERVIEW
 * --------
 * SpriteSheetCache stores *all* SpriteSheet definitions created by
 * SystemLoader + SpriteDataLoader. It provides fast, read‑only access to
 * SpriteSheets by name.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store SpriteSheets globally (animation metadata, frames, speed, loop)
 * • Provide lookup by string key (sheetName)
 * • Ensure SpriteSheets are shared across all entities (no duplication)
 *
 * NOT RESPONSIBLE FOR
 * --------------------
 * • Loading JSON (SystemLoader handles file I/O)
 * • Parsing JSON (SpriteDataLoader handles conversion)
 * • Loading textures (TextureManager)
 * • Animation playback (AnimationSystem)
 * • Rendering (RenderSystem)
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • SpriteSheetCache performs ZERO file I/O.
 * • SpriteSheetCache performs ZERO path resolution.
 * • Only SystemLoader may insert SpriteSheets into this cache.
 *
 * LIFETIME
 * --------
 * SpriteSheets are loaded once at startup and remain valid for the entire
 * runtime. SpriteComponent stores only a pointer to these sheets.
 *
 * USAGE
 * -----
 * SystemLoader:
 *      SpriteSheetCache::Register("player_run", sheet);
 *
 * AnimationSystem:
 *      const SpriteSheet* sheet = SpriteSheetCache::Get("player_run");
 *
 * ============================================================================
 */

namespace Game
{
    class SpriteSheetCache
    {
    public:
        /**
         * @brief Register a SpriteSheet under a given name.
         *
         * @param name  Unique key for this sheet (e.g., "player_run")
         * @param sheet SpriteSheet object (copied into cache)
         */
        static void Register(const std::string& name,
                             const SpriteSheet& sheet);

        /**
         * @brief Retrieve a SpriteSheet by name.
         *
         * @param name Name of the sheet (e.g., "player_run")
         * @return Pointer to SpriteSheet, or nullptr if not found.
         */
        static const SpriteSheet* Get(const std::string& name);

    private:
        // Global registry of all SpriteSheets
        static std::unordered_map<std::string, SpriteSheet> s_sheets;
    };
} // namespace Game
