#pragma once

/**
 * ============================================================================
 * @file EntityLoader.h
 * @brief Data‑driven entity construction from JSON templates.
 *
 * OVERVIEW
 * --------
 * EntityLoader consumes already‑parsed JSON templates and constructs ECS
 * entities. It performs ZERO file I/O and ZERO path resolution.
 *
 * Responsibilities:
 *   • Allocate ECS::Entity IDs via EntityRegistry
 *   • Attach and configure ECS components based on JSON
 *   • Configure sprite metadata using SpriteSheetCache
 *   • Cache the last loaded JSON for post‑processing (MonsterFactory)
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 *   • File I/O (SystemLoader owns all file reading)
 *   • JSON parsing from disk
 *   • Texture loading (SystemLoader + SpriteDataLoader)
 *   • AI defaults (MonsterFactory handles missing AI components)
 *
 * ============================================================================
 */

#include <string>
#include <nlohmann/json.hpp>

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "Engine/Rendering/TextureManager.h"
#include "Game/System/EntityDataEntry.h"


namespace Game
{
    using json = nlohmann::json;

    class EntityLoader
    {
    public:

        EntityLoader(ECS::EntityRegistry& registry,
                     ECS::ComponentManager& components,
                     TextureManager& textureManager);

        /**
         * @brief Construct an ECS entity from an already‑parsed JSON template.
         */
        ECS::Entity LoadFromJson(const json& root);

        const json& GetLastLoadedJSON() const { return m_lastJSON; }

        void SetCurrentEntityDef(const EntityDataEntry& def)
        {
            m_currentEntityDef = def;
        }


    private:
        ECS::EntityRegistry&   m_registry;
        ECS::ComponentManager& m_components;
        TextureManager&        m_textureManager;
        Game::EntityDataEntry m_currentEntityDef;


        json                   m_lastJSON;

        // Component loaders
        void LoadTransform(ECS::Entity e, const json& j);
        void LoadPhysics(ECS::Entity e, const json& j);
        void LoadInput(ECS::Entity e, const json& j);
        void LoadPlayerState(ECS::Entity e, const json& j);
        void LoadFacing(ECS::Entity e, const json& j);
        void LoadCollision(ECS::Entity e, const json& j);
        void LoadHurtbox(ECS::Entity e, const json& j);
        void LoadHitbox(ECS::Entity e, const json& j);
        void LoadHealth(ECS::Entity e, const json& j);
        void LoadCombatStats(ECS::Entity e, const json& j);
        void LoadMovementStats(ECS::Entity e, const json& j);

        /**
         * @brief Loads SpriteComponent and resolves animations via SpriteSheetCache.
         *        NO file I/O. NO path resolution.
         */
        void LoadSprite(ECS::Entity e,
                        const json& jSprite);

        void LoadPlayerTag(ECS::Entity e, const json& j);
        void LoadCorpseComponent(ECS::Entity e, const json& j);

        // AI components
        void LoadAIState(ECS::Entity e, const json& j);
        void LoadAIPatrol(ECS::Entity e, const json& j);
        void LoadAITarget(ECS::Entity e, const json& j);
        void LoadAIVision(ECS::Entity e, const json& j);
    };
} // namespace Game
