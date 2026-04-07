#pragma once

/**
 * ============================================================================
 * @file MonsterFactory.h
 * @brief Configures monster entities using preloaded metadata + JSON templates.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * MonsterFactory is a *data-driven configurator*. It does NOT create entity IDs.
 * It does NOT perform any file I/O. It does NOT load textures or resolve paths.
 *
 * SystemLoader is responsible for loading:
 *   • EntityDataIndex.json (metadata)
 *   • All monster JSON templates (parsed into memory)
 *
 * EntityLoader is responsible for:
 *   • Populating an existing ECS entity from a JSON template
 *
 * MonsterFactory is responsible for:
 *   • Applying sprite overrides (scale, pivot, feet offset)
 *   • Ensuring required AI components exist
 *   • Ensuring a CollisionComponent exists
 *   • Applying level-based stat scaling
 *   • Applying optional random prefix modifiers
 *
 * MonsterFactory does NOT:
 *   • Create entity IDs (SpawnConductor does that)
 *   • Perform file I/O
 *   • Load textures or animations
 *   • Decide spawn positions
 *   • Implement AI logic or combat behavior
 *   • Handle loot, corpses, or world integration
 *
 * SpawnConductor is the system that decides *when* monsters are created and
 * *where* they are placed in the world.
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

    class MonsterFactory
    {
    public:

        /**
         * @brief Configures an existing monster entity using preloaded data.
         *
         * This function:
         *   • Uses EntityLoader to populate the entity from JSON
         *   • Applies sprite overrides (scale, pivot, feet offset)
         *   • Ensures AI components exist
         *   • Ensures a CollisionComponent exists
         *   • Applies level-based stat scaling
         *   • Applies optional random prefix modifiers
         *
         * @param e             The entity ID created by SpawnConductor
         * @param registry      Global ECS registry (currently unused)
         * @param components    Global ECS component manager
         * @param loader        EntityLoader that populates ECS entities from JSON
         * @param def           Entity metadata (id, category, config paths)
         * @param templateJson  Preloaded monster JSON template
         * @param level         Monster level (1–4 recommended)
         */
        static void CreateInto(
            ECS::Entity e,
            ECS::EntityRegistry& registry,
            ECS::ComponentManager& components,
            Game::EntityLoader& loader,
            const EntityDataEntry& def,
            const nlohmann::json& templateJson,
            int level
        );

        /**
         * @brief Ensures required AI components exist, adding defaults if missing.
         */
        static void EnsureAIComponents(
            ECS::ComponentManager& components,
            ECS::Entity e
        );

    private:

        static void ApplySpriteOverrides(
            ECS::ComponentManager& components,
            ECS::Entity e,
            const nlohmann::json& json
        );

        static void ApplyLevelScaling(
            ECS::ComponentManager& components,
            ECS::Entity e,
            int level
        );

        static void ApplyRandomPrefix(
            ECS::ComponentManager& components,
            ECS::Entity e
        );
    };
} // namespace Game
