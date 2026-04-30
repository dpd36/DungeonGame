#pragma once

/**
 * ============================================================================
 * @file SpawnRequest.h
 * @brief Unified spawn instruction used by GameLoader → SpawnConductor.
 *
 * OVERVIEW
 * --------
 * SpawnRequest is a simple, immutable data structure representing a single
 * entity spawn event. It is produced by GameLoader and consumed by
 * SpawnConductor.
 *
 * SpawnRequest contains:
 *   • entityId (PMMMXX)
 *   • level    (XX)
 *   • gridX, gridY (tile coordinates)
 *   • source   (Direct or BiomePool)
 *
 * No file I/O, no JSON, no name-based spawning.
 *
 * PMMMXX FORMAT (6 digits)
 * ------------------------
 *      P  MMM  XX
 *      |  |    |
 *      |  |    └── Level (00–99)
 *      |  └────── Monster/Item family (000–999)
 *      └───────── Category (1 = monster, 2 = item, etc.)
 *
 * SpawnRequest is the ONLY format used for spawning entities in the engine.
 *
 * ============================================================================
 */

#include <cstdint>
#include <string>

namespace Game
{
    enum class SpawnSource : uint8_t
    {
        Direct = 0,     ///< Explicit PMMMXX from ChunkTemplate
        BiomePool = 1   ///< PMMMXX chosen from BiomeSpawnRules
    };

    struct SpawnRequest
    {
        int entityId = 0;   ///< PMMMXX (6 digits)
        int level    = 0;   ///< XX (derived from entityId % 100)

        int gridX = 0;      ///< Tile coordinate (not world-space)
        int gridY = 0;      ///< Tile coordinate (not world-space)

        SpawnSource source = SpawnSource::Direct;

        // Runtime/world-space spawn path (used for projectiles)
        bool useWorldPosition = false;
        float worldX = 0.0f;
        float worldY = 0.0f;

        // Optional pickup quantity override.
        // -1 means use the quantity defined in the pickup entity JSON.
        int pickupQuantityOverride = -1;

        // Optional projectile launch metadata
        float velocityX = 0.0f;
        float velocityY = 0.0f;

        // Optional runtime state overrides used by save/load restoration.
        bool overrideHealth = false;
        int healthCurrent = 0;
        int healthMax = 0;

        bool overrideInventory = false;
        int inventoryGold = 0;
        int inventoryLesserHealingPotions = 0;
        int inventoryHealingPotions = 0;
        int inventoryGreaterHealingPotions = 0;

        bool overrideFacing = false;
        std::string facingDirection;
    };
} // namespace Game
