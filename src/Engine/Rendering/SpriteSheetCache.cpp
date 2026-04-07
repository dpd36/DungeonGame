/**
 * ============================================================================
 * @file SpriteSheetCache.cpp
 * @brief Implementation of the global SpriteSheet registry.
 *
 * OVERVIEW
 * --------
 * SpriteSheetCache is a pure in‑memory registry. It stores SpriteSheet objects
 * created by SystemLoader + SpriteDataLoader and provides fast lookup by name.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - SpriteSheetCache performs ZERO file I/O.
 * - SpriteSheetCache performs ZERO path resolution.
 * - SpriteSheetCache never loads textures or JSON.
 * - SystemLoader is the ONLY subsystem that:
 *      • Loads sprite metadata JSON
 *      • Loads textures
 *      • Constructs SpriteSheet objects
 *      • Registers them here
 *
 * LIFETIME
 * --------
 * SpriteSheets remain valid for the entire runtime. SpriteComponent stores only
 * a pointer to these sheets.
 *
 * ============================================================================
 */

#include "Engine/Rendering/SpriteSheetCache.h"

namespace Game
{
    // Global registry of SpriteSheets
    std::unordered_map<std::string, SpriteSheet> SpriteSheetCache::s_sheets;

    // ----------------------------------------------------------------------------
    // Register
    // ----------------------------------------------------------------------------
    void SpriteSheetCache::Register(const std::string& name,
                                    const SpriteSheet& sheet)
    {
        // Overwrites existing entry if name already exists
        s_sheets[name] = sheet;
    }

    // ----------------------------------------------------------------------------
    // Get
    // ----------------------------------------------------------------------------
    const SpriteSheet* SpriteSheetCache::Get(const std::string& name)
    {
        auto it = s_sheets.find(name);
        return (it != s_sheets.end()) ? &it->second : nullptr;
    }

} // namespace Game
