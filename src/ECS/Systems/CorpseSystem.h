#pragma once

/**
 * ============================================================================
 * @file CorpseSystem.h
 * @brief Spawns corpse entities when death animations finish.
 *
 * OVERVIEW
 * --------
 * CorpseSystem is the final stage of the death pipeline. It listens for
 * entities whose PlayerState transitions to DeadFinished, then:
 *
 *   • Spawns a corpse entity
 *   • Copies TransformComponent
 *   • Creates a SpriteComponent using CorpseComponent metadata
 *   • Applies directional corpse animation (east/west)
 *   • Destroys the original entity
 *
 * This system performs NO file I/O. All sprite metadata is already loaded
 * by SystemLoader and passed through SpriteDataLoader.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Detect entities with:
 *       - PlayerStateComponent.state == DeadFinished
 *       - CorpseComponent
 *       - TransformComponent
 *
 *   • Spawn corpse entity:
 *       - Copy TransformComponent
 *       - Create SpriteComponent from corpse JSON
 *       - Copy FacingComponent (optional)
 *
 *   • Destroy original entity after corpse creation
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • Death detection (DamageSystem)
 *   • Animation completion (AnimationSystem)
 *   • File I/O (SystemLoader handles all loading)
 *   • Texture loading (TextureManager)
 *
 * CHANGE LOG (SCRUM‑DeathPipeline)
 * --------------------------------
 *   • Introduced new CorpseSystem to isolate corpse spawning logic
 *   • Removed corpse logic from DamageSystem
 *   • Integrated with AnimationSystem’s DeadFinished transition
 *   • Added directional corpse animation support
 *
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "ECS/SystemOrder.h"

#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/CorpseComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "Game/System/SystemLoader/LoadEntityDataIndex.h"

#include "Engine/Rendering/TextureManager.h"

namespace ECS
{
    class CorpseSystem : public System
    {
    public:
        CorpseSystem(Game::TextureManager& textureManager,
                     const Game::EntityDataIndex& entityIndex)
            : System(SystemPhase::Logic)
            , m_textureManager(textureManager)
            , m_entityIndex(entityIndex)
        {
        }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        Game::TextureManager& m_textureManager;
        const Game::EntityDataIndex& m_entityIndex;
    };
}
