#include "SoftSeparationSystem.h"

#include <algorithm>
#include <cmath>
#include <vector>

/**
 * ============================================================================
 * @file SoftSeparationSystem.cpp
 * @brief Implements soft player/enemy body spacing.
 *
 * WHY THIS EXISTS
 * ---------------
 * Player/enemy hard AABB collision creates unstable cases when the player is
 * between an enemy and solid tile geometry. The enemy AI continues trying to
 * move into the player, while CollisionSystem tries to resolve tiles, causing
 * jitter, pinning, or wedge-lock.
 *
 * This system gives enemies physical presence without making them hard tile-like
 * blockers. It applies a small horizontal correction when player and enemy body
 * colliders overlap.
 *
 * DESIGN RULES
 * ------------
 *   • Separate horizontally only.
 *   • Never push vertically.
 *   • Enemy yields more than the player.
 *   • Player receives a small body-block response.
 *   • Tile collision still owns hard world constraints.
 *   • Hitbox/hurtbox systems still own combat interactions.
 *
 * ============================================================================
 */

namespace ECS
{
    void SoftSeparationSystem::Update(EntityRegistry&,
                                      ComponentManager& components,
                                      float dt)
    {
        std::vector<Entity> players;
        std::vector<Entity> enemies;

        // ---------------------------------------------------------------------
        // Gather player bodies.
        // ---------------------------------------------------------------------
        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag&)
            {
                if (components.Has<TransformComponent>(e) &&
                    components.Has<CollisionComponent>(e))
                {
                    players.push_back(e);
                }
            }
        );

        // ---------------------------------------------------------------------
        // Gather enemy bodies.
        // ---------------------------------------------------------------------
        components.ForEach<EnemyTag>(
            [&](Entity e, EnemyTag&)
            {
                // Dead enemies/corpses should not participate in soft body separation.
                if (components.Has<HealthComponent>(e))
                {
                    const auto& health = components.Get<HealthComponent>(e);
                    if (!health.alive || health.current <= 0)
                        return;
                }
        
                if (components.Has<TransformComponent>(e) &&
                    components.Has<CollisionComponent>(e))
                {
                    enemies.push_back(e);
                }
            }
        );

        // ---------------------------------------------------------------------
        // Tuning
        //
        // SEPARATION_STRENGTH:
        //   Higher values separate bodies faster.
        //
        // MAX_PUSH_PER_FRAME:
        //   Prevents large correction snaps and keeps behavior stable.
        //
        // PLAYER_SHARE / ENEMY_SHARE:
        //   Enemy yields more so enemies cannot easily pin the player into tiles.
        // ---------------------------------------------------------------------
        constexpr float SEPARATION_STRENGTH = 30.0f;
        constexpr float MAX_PUSH_PER_FRAME  = 6.0f;

        constexpr float PLAYER_SHARE = 0.30f;
        constexpr float ENEMY_SHARE  = 0.70f;

        for (Entity player : players)
        {
            auto& playerTr  = components.Get<TransformComponent>(player);
            auto& playerCol = components.Get<CollisionComponent>(player);

            float pL, pT, pR, pB;
            ComputeAABB(playerTr, playerCol, pL, pT, pR, pB);

            for (Entity enemy : enemies)
            {
                auto& enemyTr  = components.Get<TransformComponent>(enemy);
                auto& enemyCol = components.Get<CollisionComponent>(enemy);

                float eL, eT, eR, eB;
                ComputeAABB(enemyTr, enemyCol, eL, eT, eR, eB);

                const float overlapX =
                    std::min(pR, eR) - std::max(pL, eL);

                const float overlapY =
                    std::min(pB, eB) - std::max(pT, eT);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                // -----------------------------------------------------------------
                // Horizontal-only separation.
                //
                // If vertical overlap is smaller than horizontal overlap, this is
                // more likely a vertical stacking/corner case. Skip it so this
                // system never behaves like floor/ceiling collision.
                // -----------------------------------------------------------------
                if (overlapX >= overlapY)
                    continue;

                const float playerCenterX = (pL + pR) * 0.5f;
                const float enemyCenterX  = (eL + eR) * 0.5f;

                // Direction from player toward enemy.
                //   enemy right of player => dir = +1
                //   enemy left of player  => dir = -1
                const float dir =
                    (enemyCenterX >= playerCenterX) ? 1.0f : -1.0f;

                const float push =
                    std::min(overlapX * SEPARATION_STRENGTH * dt,
                             MAX_PUSH_PER_FRAME);

                const float playerMove = push * PLAYER_SHARE;
                const float enemyMove  = push * ENEMY_SHARE;

                // Push player away from enemy slightly.
                playerTr.x -= dir * playerMove;

                // Push enemy away from player more strongly.
                enemyTr.x += dir * enemyMove;

                // -----------------------------------------------------------------
                // Stop velocity that keeps driving the bodies into each other.
                //
                // We only zero the component of velocity that is actively pushing
                // into the overlap. This avoids killing unrelated movement.
                // -----------------------------------------------------------------
                if (components.Has<PhysicsComponent>(player))
                {
                    auto& playerPhys = components.Get<PhysicsComponent>(player);

                    if ((dir > 0.0f && playerPhys.vx > 0.0f) ||
                        (dir < 0.0f && playerPhys.vx < 0.0f))
                    {
                        playerPhys.vx = 0.0f;
                    }
                }

                if (components.Has<PhysicsComponent>(enemy))
                {
                    auto& enemyPhys = components.Get<PhysicsComponent>(enemy);

                    if ((dir > 0.0f && enemyPhys.vx < 0.0f) ||
                        (dir < 0.0f && enemyPhys.vx > 0.0f))
                    {
                        enemyPhys.vx = 0.0f;
                    }
                }

                // Refresh player AABB after movement so multiple enemies separate
                // against the player's current body position this frame.
                ComputeAABB(playerTr, playerCol, pL, pT, pR, pB);
            }
        }
    }

    void SoftSeparationSystem::ComputeAABB(const TransformComponent& tr,
                                           const CollisionComponent& col,
                                           float& left,
                                           float& top,
                                           float& right,
                                           float& bottom) const
    {
        const float boxLeft   = tr.x + col.offsetX;
        const float boxBottom = tr.y + col.offsetY;

        left   = boxLeft;
        right  = boxLeft + col.width;

        bottom = boxBottom;
        top    = boxBottom - col.height;
    }
}