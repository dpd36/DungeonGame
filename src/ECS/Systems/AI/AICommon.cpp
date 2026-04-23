/**
 * ============================================================================
 * @file AICommon.cpp
 * @brief Implementation of shared helper utilities for AI systems.
 *
 * OVERVIEW
 * --------
 * AICommon provides reusable helper functions used across all AI subsystems.
 * These helpers encapsulate common calculations such as direction vectors,
 * tile collision queries, ledge detection, and combat-related distance checks.
 *
 * DESIGN GOALS
 * ------------
 * • Stateless and deterministic
 * • No ECS mutation (read-only helpers)
 * • Prevent logic duplication across AI systems
 *
 * USAGE
 * -----
 * Used by:
 *   • AISenseSystem
 *   • AIStateSystem
 *   • AICombatSystem
 *   • AIMovementSystem
 *
 * NOTES
 * -----
 * • This file must NOT modify gameplay state.
 * • This file must NOT depend on system execution order.
 * • All helpers should be safe to call from any AI system.
 *
 * ============================================================================
 */

#include "AICommon.h"

#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/HitboxComponent.h"

#include <cmath>
#include <algorithm>

namespace ECS::AICommon
{
    void Normalize(float& dx, float& dy)
    {
        float len = std::sqrt(dx * dx + dy * dy);
        if (len > 0.0001f)
        {
            dx /= len;
            dy /= len;
        }
        else
        {
            dx = 0.0f;
            dy = 0.0f;
        }
    }

    bool IsSolidAtAnyLayer(const Game::TilemapCollision* collision,
                           int worldX,
                           int worldY)
    {
        if (!collision)
            return false;

        for (std::size_t layer = 0; layer < 3; ++layer)
        {
            if (collision->IsSolidAtWorld(layer, worldX, worldY))
                return true;
        }

        return false;
    }

    float GetFrontFootX(const TransformComponent& tr,
                        const CollisionComponent* col,
                        Game::Direction::Type dir)
    {
        if (!col)
            return tr.x;

        const float leftEdge  = tr.x + col->offsetX;
        const float rightEdge = leftEdge + col->width;

        const bool facingRight =
            dir == Game::Direction::East ||
            dir == Game::Direction::NorthEast ||
            dir == Game::Direction::SouthEast;

        return facingRight ? rightEdge : leftEdge;
    }

    bool IsAirMovementMode(const MovementModeComponent* movementMode)
    {
        if (!movementMode)
            return false;

        return movementMode->mode == MovementMode::Flying ||
               movementMode->mode == MovementMode::Hovering;
    }

    bool IsPlayerAttackIncoming(Entity player,
                                ComponentManager& components)
    {
        if (!components.Has<PlayerStateComponent>(player))
            return false;

        const auto& state = components.Get<PlayerStateComponent>(player);
        return state.state == PlayerState::Attack;
    }

    bool IsFacingIncomingAttack(Entity self,
                                Entity player,
                                ComponentManager& components)
    {
        if (!components.Has<TransformComponent>(self) ||
            !components.Has<TransformComponent>(player) ||
            !components.Has<FacingComponent>(self))
        {
            return false;
        }

        const auto& selfTr   = components.Get<TransformComponent>(self);
        const auto& playerTr = components.Get<TransformComponent>(player);
        const auto& facing   = components.Get<FacingComponent>(self);

        const float dx = playerTr.x - selfTr.x;

        if (dx >= 0.0f)
        {
            return facing.dir == Game::Direction::East ||
                   facing.dir == Game::Direction::NorthEast ||
                   facing.dir == Game::Direction::SouthEast;
        }

        return facing.dir == Game::Direction::West ||
               facing.dir == Game::Direction::NorthWest ||
               facing.dir == Game::Direction::SouthWest;
    }

    float ComputeStopDistance(Entity self,
                              Entity player,
                              ComponentManager& components)
    {
        float playerHalfWidth = 10.0f;
        if (components.Has<HurtboxComponent>(player))
        {
            const auto& playerHurt = components.Get<HurtboxComponent>(player);
            playerHalfWidth = playerHurt.width * 0.5f;
        }

        float attackReach = 40.0f;
        if (components.Has<HitboxComponent>(self))
        {
            const auto& hitbox = components.Get<HitboxComponent>(self);
            attackReach = std::max(std::abs(hitbox.offsetX),
                                   std::abs(hitbox.offsetX + hitbox.width));
        }

        return attackReach + playerHalfWidth - 6.0f;
    }
}