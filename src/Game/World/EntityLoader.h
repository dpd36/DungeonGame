#pragma once

/**
 * ============================================================================
 * @file EntityLoader.h
 * @brief Pure data‑driven ECS entity constructor from JSON templates.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * EntityLoader is responsible ONLY for:
 *   • Attaching and configuring ECS components on an EXISTING entity
 *   • Binding animations using SpriteSheetCache (already loaded by SystemLoader)
 *   • Caching the last loaded JSON for post‑processing (MonsterFactory)
 *   • Storing the current EntityDataEntry for animation auto-binding
 *
 * EntityLoader performs ZERO:
 *   • Entity creation (SpawnConductor owns registry.Create())
 *   • File I/O
 *   • Path resolution
 *   • Texture loading
 *   • World placement
 *   • AI logic
 *   • Spawn logic
 *
 * SystemLoader loads all JSON + sprite metadata.
 * SpawnConductor decides when/where entities enter the world.
 * Factories (MonsterFactory, PlayerFactory) configure entities after construction.
 *
 * EntityLoader simply populates an existing entity with components.
 * ============================================================================
 */

#include <string>
#include <nlohmann/json.hpp>

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "Engine/Rendering/TextureManager.h"
#include "Game/System/EntityDataEntry.h"
#include "ECS/Components/BossTagComponent.h"

namespace Game
{
    using json = nlohmann::json;

    class EntityLoader
    {
    public:

        /**
         * @brief Construct an EntityLoader bound to the ECS registry + component manager.
         *
         * @param registry        Global ECS entity registry
         * @param components      Global ECS component manager
         * @param textureManager  TextureManager (used only for sprite metadata resolution)
         */
        EntityLoader(ECS::EntityRegistry& registry,
                     ECS::ComponentManager& components,
                     TextureManager& textureManager);

        /**
         * @brief Populate an existing ECS entity with components from JSON.
         *
         * This function:
         *   • Does NOT create the entity (SpawnConductor already did)
         *   • Attaches all components defined in the JSON
         *   • Auto-binds animations using SpriteSheetCache
         *
         * This function does NOT:
         *   • Place the entity in the world
         *   • Perform any file I/O
         *   • Resolve paths
         */
        void LoadInto(ECS::Entity e, const json& root);

        /**
         * @brief Returns the last JSON used to construct an entity.
         *        Used by MonsterFactory for sprite overrides.
         */
        const json& GetLastLoadedJSON() const { return m_lastJSON; }

        /**
         * @brief Sets the metadata for the entity currently being loaded.
         *        Required for animation auto-binding.
         */
        void SetCurrentEntityDef(const EntityDataEntry& def)
        {
            m_currentEntityDef = def;
        }

    private:

        // ---------------------------------------------------------------------
        // ECS references
        // ---------------------------------------------------------------------
        ECS::EntityRegistry&   m_registry;
        ECS::ComponentManager& m_components;
        TextureManager&        m_textureManager;

        // Metadata for the entity currently being loaded
        Game::EntityDataEntry  m_currentEntityDef;

        // Cached JSON for post-processing (MonsterFactory)
        json                   m_lastJSON;

        // ---------------------------------------------------------------------
        // Component loaders (pure data → ECS components)
        // ---------------------------------------------------------------------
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
        void LoadInventory(ECS::Entity e, const json& j);
        void LoadPickup(ECS::Entity e, const json& j);
        void LoadSound(ECS::Entity e, const nlohmann::json& j);

        void LoadChestComponent(ECS::Entity e, const json& j);

        /**
         * @brief Loads SpriteComponent and resolves animations via SpriteSheetCache.
         *        NO file I/O. NO path resolution. NO texture loading.
         */
        void LoadSprite(ECS::Entity e, const json& jSprite);

        void LoadPlayerTag(ECS::Entity e, const json& j);
        void LoadEnemyTag(ECS::Entity e, const json& j);
        void LoadBossTag(ECS::Entity e, const json& j);
        void LoadCorpseComponent(ECS::Entity e, const json& j);

        // AI components
        void LoadAIState(ECS::Entity e, const json& j);
        void LoadAIPatrol(ECS::Entity e, const json& j);
        void LoadAITarget(ECS::Entity e, const json& j);
        void LoadAIVision(ECS::Entity e, const json& j);
        void LoadAIMemory(ECS::Entity e, const json& j);
        void LoadAIBlock(ECS::Entity e, const json& j);
        void LoadAIRanged(ECS::Entity e, const json& j);
        void LoadAIJump(ECS::Entity e, const json& j);
        void LoadMovementMode(ECS::Entity e, const json& j);
        void LoadLightSource(ECS::Entity e, const json& j);
    };
} // namespace Game

