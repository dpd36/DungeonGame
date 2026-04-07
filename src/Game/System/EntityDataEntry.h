#pragma once

/**
 * ============================================================================
 * @file EntityDataEntry.h
 * @brief Defines the unified entity metadata structure used by the engine.
 *
 * OVERVIEW
 * --------
 * EntityDataEntry is the authoritative metadata record for every entity
 * defined in EntityDataIndex.json. It contains ONLY data — no logic — and is
 * used by:
 *
 *   • SystemLoader (to populate entries)
 *   • LoadEntityDataIndex (to parse JSON)
 *   • MonsterFactory / PlayerFactory / ItemFactory (to construct entities)
 *   • SpawnConductor (to resolve typed PMMMXX IDs)
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Store entity metadata:
 *       - id             (typed PMMMXX)
 *       - category       ("Monster", "Player", "Item", etc.)
 *       - entityConfig   (path to entity JSON template)
 *       - spriteMetadata (path to sprite metadata JSON)
 *       - textureRoot    (root folder for textures)
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • File I/O
 *   • JSON parsing
 *   • Entity instantiation
 *   • Sprite loading
 *
 * ============================================================================
 */

#include <string>

namespace Game
{
    struct EntityDataEntry
    {
        int id = 0;                     ///< Typed PMMMXX entity ID
        std::string name;               ///< Human-readable name (e.g. "Goblin", "PotionSmall")
        std::string category;           ///< Entity category ("Monster", "Player", etc.)
        
        // project-relative paths (SystemLoader resolves to absolute)
        std::string entityConfig;       ///< Path to entity JSON template
        std::string spriteMetadata;     ///< Path to sprite metadata JSON
        std::string textureRoot;        ///< Root folder for textures
    };
}