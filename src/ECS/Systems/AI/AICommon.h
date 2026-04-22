#pragma once

/**
 * ============================================================================
 * @file AICommon.h
 * @brief Shared helper utilities for AI systems.
 *
 * OVERVIEW
 * --------
 * AICommon centralizes reusable helper logic used across all AI subsystems.
 * This prevents duplication between AISense, AIState, AICombat, and
 * AIMovement systems.
 *
 * These helpers are intentionally:
 *   • Stateless
 *   • Deterministic
 *   • Pure utility functions (no side effects beyond queries)
 *
 * RESPONSIBILITIES:
 *   - Provides:
 *        • Vector normalization helpers
 *        • Tile collision / solidity checks
 *        • Front-foot sampling for ledge detection
 *        • Air movement detection
 *        • Player attack detection helpers
 *        • Facing direction checks
 *        • Melee stop-distance calculation
 *
 * NOTES:
 *   - This file contains NO ECS system logic.
 *   - This file must NOT modify gameplay state.
 *   - All AI subsystems may safely depend on this.
 * ============================================================================
 */

#include "ECS/Entity.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/CollisionComponent.h"

#include "Engine/Physics/TilemapCollision.h"
#include "Engine/Rendering/Direction.h"

namespace ECS::AICommon
{
    void Normalize(float& dx, float& dy);

    bool IsSolidAtAnyLayer(const Game::TilemapCollision* collision,
                           int worldX,
                           int worldY);

    float GetFrontFootX(const TransformComponent& tr,
                        const CollisionComponent* col,
                        Game::Direction::Type dir);

    bool IsAirMovementMode(const MovementModeComponent* movementMode);

    bool IsPlayerAttackIncoming(Entity player,
                                ComponentManager& components);

    bool IsFacingIncomingAttack(Entity self,
                                Entity player,
                                ComponentManager& components);

    float ComputeStopDistance(Entity self,
                              Entity player,
                              ComponentManager& components);
}