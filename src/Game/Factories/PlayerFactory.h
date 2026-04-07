#pragma once

/**
 * ============================================================================
 * @file PlayerFactory.h
 * @brief Configures Player-category entities using preloaded metadata + JSON.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * PlayerFactory is a *data-driven configurator*. It does NOT create entity IDs.
 * It does NOT perform file I/O. It does NOT load textures or animations.
 *
 * SystemLoader is responsible for loading:
 *   • EntityDataIndex.json (metadata)
 *   • All player JSON templates (parsed into memory)
 *
 * EntityLoader is responsible for:
 *   • Populating an existing ECS entity from a JSON template
 *
 * PlayerFactory is responsible for:
 *   • Ensuring PlayerTag exists
 *   • Adding future player-specific components (stats, inventory, input)
 *   • Performing player-specific initialization
 *
 * PlayerFactory does NOT:
 *   • Create entity IDs (SpawnConductor does that)
 *   • Decide spawn positions
 *   • Implement gameplay logic (input, combat, inventory, etc.)
 *   • Handle world integration (SpawnConductor does that)
 *
 * SpawnConductor is the system that decides *when* the player is created and
 * *where* the player is placed in the world.
 * ============================================================================
 */

#include <nlohmann/json.hpp>

// ECS Core
#include "ECS/Entity.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

// Game World
#include "Game/World/EntityLoader.h"

namespace Game
{
    struct EntityDataEntry;

    class PlayerFactory
    {
    public:
        /**
         * @brief Configures an existing Player entity using preloaded data.
         *
         * This function:
         *   • Uses EntityLoader to populate the entity from JSON
         *   • Ensures PlayerTag exists
         *   • Provides a clean extension point for future player-specific components
         *
         * @param e             The entity ID created by SpawnConductor
         * @param registry      Global ECS registry (currently unused)
         * @param components    Global ECS component manager
         * @param loader        EntityLoader that populates ECS entities from JSON
         * @param def           Entity metadata (id, category, config paths)
         * @param json          Preloaded player JSON template
         * @param level         Player level (reserved for future scaling)
         */
        static void CreateInto(ECS::Entity e,
                               ECS::EntityRegistry& registry,
                               ECS::ComponentManager& components,
                               Game::EntityLoader& loader,
                               const EntityDataEntry& def,
                               const nlohmann::json& json,
                               int level);
    };
} // namespace Game
