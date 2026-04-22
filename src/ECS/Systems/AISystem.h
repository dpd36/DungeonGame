#pragma once

/**
 * @file AISystem.h
 * @brief Entity‑driven AI behavior system (Idle, Patrol, Alerted, Chase, Attack, Flee).
 *
 * CHANGE LOG (SCRUM‑165):
 *  - Rebuilt AI from scratch for ECS architecture (replaces legacy OOP AI).
 *  - Added support for 8‑direction movement via Direction::FromVector().
 *  - Added modular AI components:
 *        • AIStateComponent
 *        • AIVisionComponent
 *        • AIPatrolComponent
 *        • AITargetComponent
 *  - Integrated with PhysicsComponent for movement intent.
 *  - Integrated with FacingComponent for animation direction.
 *  - Added player detection (vision radius + lose‑sight timer).
 *  - Added behavior pipeline: Idle → Patrol → Chase → Attack → Flee.
 *
 * Responsibilities:
 *   - Reads:
 *        • AIStateComponent (current behavior + timer)
 *        • AIVisionComponent (detection radius)
 *        • AIPatrolComponent (optional patrol path)
 *        • AITargetComponent (optional explicit target)
 *        • TransformComponent (AI + player positions)
 *        • PhysicsComponent (movement intent)
 *        • FacingComponent (direction for animation)
 *
 *   - Writes:
 *        • PhysicsComponent.ax/ay (movement intent)
 *        • FacingComponent.dir (direction for animation)
 *        • AIStateComponent.state (behavior transitions)
 *
 * Notes:
 *   - This system does NOT:
 *        • Move entities (PhysicsSystem handles velocity integration)
 *        • Resolve collisions (CollisionSystem handles that)
 *        • Choose animations (AnimationSelectionSystem handles that)
 *        • Spawn hitboxes (CombatSystem handles that)
 *
 *   - AI behavior is frame‑based, not fixed‑step.
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "Game/World/Spawner.h"
#include "ECS/Components/AIRangedComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/AIJumpComponent.h"
#include "ECS/Components/AIDropDownComponent.h"
#include "Engine/Physics/TilemapCollision.h"

namespace ECS
{
    class AISystem : public System
    {
    public:
        // AI is variable‑step logic
        AISystem() : ECS::System(ECS::SystemPhase::Logic) {}

        void SetCollisionOracle(const Game::TilemapCollision* oracle)
        {
            m_collision = oracle;
        }

        void SetSpawner(Game::Spawner* spawner)
        {
            m_spawner = spawner;
        }

        /**
         * @brief Updates AI behavior for all entities with AIStateComponent.
         *
         * @param registry   Entity registry
         * @param components Component manager
         * @param dt         Delta time (seconds)
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        // AI logic does not use fixed‑step updates
        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        void UpdateIdle(Entity e, ComponentManager& c, float dt);
        void UpdatePatrol(Entity e, ComponentManager& c, float dt);
        void UpdateChase(Entity e, ComponentManager& c, float dt);
        void UpdateAttack(Entity e, ComponentManager& c, float dt);
        void UpdateFlee(Entity e, ComponentManager& c, float dt);

        bool CanSeeTarget(Entity e, ComponentManager& c, Entity target);
        void MoveToward(Entity e, ComponentManager& c, float tx, float ty, float dt);
        void MoveAway(Entity e, ComponentManager& c, float tx, float ty, float dt);

        bool TryTriggerAIJump(Entity e, ComponentManager& c);
        bool CanPerformForwardOrDownwardJump(Entity e, ComponentManager& c) const;
        bool CanDropFromCurrentLedge(Entity e, ComponentManager& c) const;
        bool IsAtDropDownLedge(Entity e, ComponentManager& c) const;
        bool TryFireProjectile(Entity e,
                               Entity target,
                               EntityRegistry& registry,
                               ComponentManager& components);

    private:
        const Game::TilemapCollision* m_collision = nullptr;
        Game::Spawner* m_spawner = nullptr;
    };
}