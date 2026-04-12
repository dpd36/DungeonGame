#pragma once
#include <string>

/**
 * ============================================================================
 * @file TileMetadata.h
 * @brief Universal collision, physics, hazard, and interaction metadata.
 *
 * OVERVIEW
 * --------
 * TileMetadata describes the *physical and semantic meaning* of a tile. It is
 * universal and content‑agnostic. It contains:
 *
 *   • Collision and physics properties
 *   • Environmental hazards
 *   • Breakable tile rules
 *   • Door and switch logic
 *   • Biome‑driven spawn pool tags
 *
 * This struct contains **no file I/O** and **no direct entity spawn logic**.
 * SystemLoader loads metadata from JSON. GameLoader interprets spawn pools.
 *
 * SPAWN SYSTEM (PMMMXX — Unified ID Format)
 * -----------------------------------------
 * Tiles do NOT spawn entities directly.
 *
 * Instead, tiles may specify:
 *
 *      randomSpawnPool = "<poolTag>"
 *
 * GameLoader + BiomeSpawnRules resolve this pool into a PMMMXX entity ID.
 *
 * PMMMXX format:
 *
 *      P  MMM  XX
 *      |  |    |
 *      |  |    └── Level (00–99)
 *      |  └────── Monster/Item family (000–999)
 *      └───────── Category (1 = monster, 2 = item, etc.)
 *
 * ============================================================================
 */
namespace Game
{
    struct TileMetadata
    {
        // -------------------------------------------------------------------------
        // Basic collision + physics
        // -------------------------------------------------------------------------
        bool  solid        = false;
        float friction     = 1.0f;

        bool  slope        = false;
        float slopeNormalX = 0.0f;
        float slopeNormalY = -1.0f;
        float slopeStrength = 0.0f;

        bool ladder = false;

        // -------------------------------------------------------------------------
        // Environmental hazards
        // -------------------------------------------------------------------------
        bool  hazard          = false;
        float damagePerSecond = 0.0f;

        bool  water = false;
        float slow  = 1.0f;

        bool gas  = false;
        bool lava = false;

        bool  sink      = false;   ///< Quicksand / sinking tile
        float sinkSpeed = 0.0f;

        // -------------------------------------------------------------------------
        // Breakable tiles
        // -------------------------------------------------------------------------
        bool  breakable = false;  ///< Tile can be destroyed
        float breakTime = 0.0f;   ///< Seconds required to break

        // -------------------------------------------------------------------------
        // Doors + switches
        // -------------------------------------------------------------------------
        bool        door     = false; ///< This tile is a door
        bool        locked   = false; ///< Door starts locked
        std::string keyTag;           ///< Which key unlocks it

        bool        switchTile = false; ///< This tile is a switch/lever
        std::string switchTag;          ///< Which door(s) it controls

        // -------------------------------------------------------------------------
        // Biome‑driven spawn pool (systemic spawning)
        // -------------------------------------------------------------------------
        std::string randomSpawnPool; ///< Pool name resolved by BiomeSpawnRules


        std::vector<std::string> tags;

        int uvIndex = -1;   // default: -1 means “use tileID - 1”


    };
} // namespace Game