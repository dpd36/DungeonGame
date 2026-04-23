#pragma once

/**
 * ============================================================================
 * @file AISenseSystem.h
 * @brief Handles AI perception, awareness, and timer updates.
 *
 * OVERVIEW
 * --------
 * AISenseSystem is responsible for updating what AI entities *know* about
 * the world. It performs player detection, manages short-term memory, and
 * advances AI-related timers.
 *
 * This system is the FIRST stage of the AI pipeline.
 *
 * RESPONSIBILITIES:
 *   - Reads:
 *        • TransformComponent (AI + player positions)
 *        • AIVisionComponent (vision radius, timers)
 *        • AIMemoryComponent (last known position, memory timers)
 *        • AIPatrolComponent (origin initialization)
 *        • CombatStatsComponent (hurt / invulnerability state)
 *
 *   - Writes:
 *        • AIMemoryComponent (alerted state, last known position)
 *        • AIVisionComponent timers
 *        • AIStateComponent timers (passive ticking)
 *        • AI cooldown timers (block, ranged, jump)
 *
 *   - Determines:
 *        • Whether AI currently sees the player
 *        • Whether AI should remain alerted after losing sight
 *
 * NOTES:
 *   - This system does NOT:
 *        • Move entities
 *        • Change AIState transitions
 *        • Perform attacks
 *
 *   - It only updates perception and time-based data.
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace ECS
{
    class AISenseSystem : public System
    {
    public:
        AISenseSystem() : ECS::System(ECS::SystemPhase::Logic) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}
    };
}