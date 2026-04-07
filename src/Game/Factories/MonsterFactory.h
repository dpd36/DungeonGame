#pragma once

/**
 * ============================================================================
 * @file MonsterFactory.h
 * @brief Creates monster entities from typed PMMMXX IDs using preloaded data.
 *
 * OVERVIEW
 * --------
 * MonsterFactory is intentionally narrow in scope. It performs ZERO file I/O.
 * It receives all required data as const references from SystemLoader:
 *
 *   • const EntityDataEntry&     (metadata: id, category, config paths)
 *   • const nlohmann::json&      (preloaded monster template JSON)
 *
 * MonsterFactory performs:
 *   • Constructing the ECS entity via EntityLoader
 *   • Applying sprite overrides
 *   • Ensuring required AI components exist
 *   • Applying level‑based stat scaling
 *   • Applying optional random prefixes
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 *   • File I/O (SystemLoader is the ONLY system that loads files)
 *   • Path resolution
 *   • Texture loading (SystemLoader + SpriteDataLoader)
 *   • Spawn positions
 *   • AI logic or combat behavior
 *   • Corpse spawning or loot drops
 *
 * ============================================================================
 */

#include <nlohmann/json.hpp>

// ECS Core
#include "ECS/Entity.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

// Game World
#include "Game/World/EntityLoader.h"

// Forward declaration ONLY — MonsterFactory must NOT include SystemLoader headers

namespace Game
{
    struct EntityDataEntry;
    class MonsterFactory
    {
    public:

        /**
         * @brief Creates a monster entity from a typed PMMMXX ID.
         *
         * @param registry       Global ECS registry
         * @param components     Global ECS component manager
         * @param loader         EntityLoader that constructs ECS entities from JSON
         * @param def            Entity metadata (id, category, config paths)
         * @param templateJson   Preloaded monster JSON template
         * @param level          Monster level (1–4 recommended)
         *
         * @return ECS::Entity representing the fully constructed monster
         */
        static ECS::Entity Create(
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