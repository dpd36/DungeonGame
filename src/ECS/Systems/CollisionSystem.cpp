#include "CollisionSystem.h"
#include "ECS/Components/SpriteComponent.h"
#include "Game/World/Tilemap.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Core/Logging/Log.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"

#include <algorithm>
#include <cmath>

/**
 * ============================================================================
 * @file CollisionSystem.cpp
 * @brief Tile + entity collision resolution using TilemapCollision oracle.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * CollisionSystem is responsible for:
 *   • Sampling the world collision oracle (TilemapCollision)
 *   • Resolving tile–entity overlaps
 *   • Resolving entity–entity overlaps
 *   • Setting PhysicsComponent::isGrounded deterministically
 *
 * It does NOT:
 *   • Integrate velocities (PhysicsSystem does that)
 *   • Own tilemaps or tilesets
 *   • Perform any rendering
 *
 * SPRITE SPACE VS COLLISION SPACE
 * -------------------------------
 * - TransformComponent:
 *     • Represents the entity's world-space anchor point (pixels).
 *     • By convention, this anchor matches the SpriteComponent pivot
 *       (pivotX, pivotY) used by the rendering/animation systems.
 *
 * - SpriteComponent:
 *     • Defines visual pivot (pivotX, pivotY in [0,1]).
 *     • Defines visual scale (scaleX, scaleY).
 *     • References a SpriteSheet that provides frame dimensions.
 *     • May define feetOffsetFromBottom for animation/IK, but
 *       CollisionSystem does not depend on it directly.
 *
 * - CollisionComponent:
 *     • Defines the collision box in *collision space*:
 *         - width / height: size of the AABB in pixels
 *         - offsetX / offsetY: offset from the *visual sprite rect*
 *           (top-left) into collision space.
 *
 * Invariants:
 *   • CollisionSystem never loads or owns sprite data.
 *   • Alignment between visual sprite and collision box is achieved by:
 *       1) Using TransformComponent as the sprite pivot in world space.
 *       2) Using SpriteComponent (pivot + scale + sheet size) to compute
 *          the visual top-left of the sprite in world space.
 *       3) Applying CollisionComponent offsets/size relative to that
 *          visual top-left to build the final AABB.
 *
 * GROUNDING INVARIANT
 * -------------------
 * An entity is considered grounded if, during this update:
 *   • It is overlapping a solid tile, AND
 *   • Its vertical velocity indicates a downward motion (landing), AND
 *   • The vertical resolution moved it UP out of the tile.
 *
 * This avoids misclassifying side/corner collisions as "grounded" and
 * prevents falling through the floor when penetration is deep.
 *
 * ============================================================================
 */

namespace ECS
{
    namespace
    {
        bool IsPlayer(Entity e, ComponentManager& components)
        {
            return components.Has<PlayerTag>(e);
        }

        bool IsMonster(Entity e, ComponentManager& components)
        {
            return components.Has<EnemyTag>(e);
        }

        bool IsPlayerMonsterPair(Entity a, Entity b, ComponentManager& components)
        {
            return (IsPlayer(a, components) && IsMonster(b, components)) ||
                   (IsMonster(a, components) && IsPlayer(b, components));
        }
    }

    void CollisionSystem::Update(EntityRegistry& registry,
                                 ComponentManager& components,
                                 float /*dt*/)
    {
        if (!m_collision)
            return;

        // 1) Reset grounded for this fixed step.
        components.ForEach<PhysicsComponent>(
            [&](Entity, PhysicsComponent& phys)
            {
                phys.isGrounded = false;
            }
        );

        // 2) Tile collisions.
        components.ForEach<CollisionComponent>(
            [&](Entity e, CollisionComponent& col)
            {
                if (!components.Has<TransformComponent>(e))
                    return;

                auto& transform = components.Get<TransformComponent>(e);
                PhysicsComponent* phys =
                    components.Has<PhysicsComponent>(e)
                    ? &components.Get<PhysicsComponent>(e)
                    : nullptr;

                SpriteComponent* sprite =
                    components.Has<SpriteComponent>(e)
                    ? &components.Get<SpriteComponent>(e)
                    : nullptr;

                ResolveTileCollisions(e, transform, phys, col, sprite);
            }
        );

        // 3) Entity–entity collisions.
        ResolveEntityCollisions(registry, components);
    }

    // -------------------------------------------------------------------------
    // TILE COLLISION (world-space sampling, pivot-at-feet model)
    // -------------------------------------------------------------------------
    void CollisionSystem::ResolveTileCollisions(Entity,
                                                TransformComponent& transform,
                                                PhysicsComponent* phys,
                                                const CollisionComponent& col,
                                                const SpriteComponent* sprite)
    {
        // Build collider AABB in world space.
        float left, top, right, bottom;
        ComputeAABB(transform, col, sprite, left, top, right, bottom);

        // In the current rendering model, Transform.x/y is the sprite pivot,
        // and pivotY = 1.0 corresponds to the FEET. So we sample the tilemap
        // at the pivot (feet), not at the AABB bottom.
        const float feetX = transform.x;
        const float feetY = transform.y;

        auto* world = m_collision->GetWorld();
        const Game::Tilemap* map = nullptr;

        if (world)
        {
            map = world->GetTilemapAtWorld(
                static_cast<int>(feetX),
                static_cast<int>(feetY)
            );
        }

        // If the entity is not over any tilemap, skip tile collision.
        if (!map)
        {
            Log::Error("collision",
                "NO TILEMAP at world pos (%.1f, %.1f)", feetX, feetY);
            return;
        }

        // Get tileset metadata from TilesetRegistry (for tile dimensions).
        const Game::Tileset& ts = Game::TilesetRegistry::GetMetadata(map->tilesetId);

        const int tileW = ts.tileWidth;
        const int tileH = ts.tileHeight;

        int minTileX = static_cast<int>(std::floor(left   / tileW));
        int maxTileX = static_cast<int>(std::floor(right  / tileW));
        int minTileY = static_cast<int>(std::floor(top    / tileH));
        int maxTileY = static_cast<int>(std::floor(bottom / tileH));

        // Clamp vertical sampling to non-negative rows to avoid sampling
        // outside the world in the negative Y direction.
        minTileY = std::max(0, minTileY);

        bool groundedThisFrame = false;

        // ---------------------------------------------------------------------
        // PASS 1: Vertical resolution
        // ---------------------------------------------------------------------
        for (int ty = minTileY; ty <= maxTileY; ++ty)
        {
            for (int tx = minTileX; tx <= maxTileX; ++tx)
            {
                const int worldX = tx * tileW;
                const int worldY = ty * tileH;

                // Check solidity across relevant layers.
                bool solid = false;
                for (std::size_t layer = 0; layer < 3; ++layer)
                {
                    if (m_collision->IsSolidAtWorld(layer, worldX, worldY))
                    {
                        solid = true;
                        break;
                    }
                }
                if (!solid)
                    continue;

                float tileLeft   = static_cast<float>(worldX);
                float tileRight  = tileLeft + tileW;
                float tileTop    = static_cast<float>(worldY);
                float tileBottom = tileTop + tileH;

                float overlapX = std::min(right,  tileRight)  - std::max(left,  tileLeft);
                float overlapY = std::min(bottom, tileBottom) - std::max(top,   tileTop);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                if (phys && phys->vy > 0.0f)
                {
                    // Falling down: resolve as landing on top of the tile.
                    transform.y -= overlapY;
                    phys->vy = 0.0f;
                    groundedThisFrame = true;
                }
                else if (phys && phys->vy < 0.0f)
                {
                    // Moving up: resolve as hitting the tile from below (ceiling).
                    transform.y += overlapY;
                    phys->vy = 0.0f;
                }
                else
                {
                    // No reliable velocity info: fall back to positional heuristic.
                    if (top < tileTop)
                    {
                        transform.y -= overlapY;
                        if (phys)
                        {
                            phys->vy = 0.0f;
                            groundedThisFrame = true;
                        }
                    }
                    else
                    {
                        transform.y += overlapY;
                        if (phys)
                            phys->vy = 0.0f;
                    }
                }

                // Recompute AABB after adjustment so subsequent tiles use updated bounds.
                ComputeAABB(transform, col, sprite, left, top, right, bottom);

                // Optional debug:
                // if (Game::DebugOverlay::Get().GetConfig().logging.collision)
                // {
                //     Game::DebugOverlay::Get().LogInfo(
                //         "ground",
                //         "AABB: left=" + std::to_string(left) +
                //         " top=" + std::to_string(top) +
                //         " right=" + std::to_string(right) +
                //         " bottom=" + std::to_string(bottom)
                //     );
                // }
            }
        }

        // ---------------------------------------------------------------------
        // PASS 2: Horizontal resolution
        // ---------------------------------------------------------------------
        for (int ty = minTileY; ty <= maxTileY; ++ty)
        {
            for (int tx = minTileX; tx <= maxTileX; ++tx)
            {
                const int worldX = tx * tileW;
                const int worldY = ty * tileH;

                // Check solidity across relevant layers (same as vertical pass).
                bool solid = false;
                for (std::size_t layer = 0; layer < 3; ++layer)
                {
                    if (m_collision->IsSolidAtWorld(layer, worldX, worldY))
                    {
                        solid = true;
                        break;
                    }
                }
                if (!solid)
                    continue;

                float tileLeft   = static_cast<float>(worldX);
                float tileRight  = tileLeft + tileW;
                float tileTop    = static_cast<float>(worldY);
                float tileBottom = tileTop + tileH;

                float overlapX = std::min(right,  tileRight)  - std::max(left,  tileLeft);
                float overlapY = std::min(bottom, tileBottom) - std::max(top,   tileTop);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                if (left < tileLeft)
                    transform.x -= overlapX;
                else
                    transform.x += overlapX;

                if (phys)
                    phys->vx = 0.0f;

                // Recompute AABB after horizontal adjustment.
                ComputeAABB(transform, col, sprite, left, top, right, bottom);
            }
        }

        if (phys)
            phys->isGrounded = groundedThisFrame;
    }

    // -------------------------------------------------------------------------
    // ENTITY–ENTITY COLLISION
    // -------------------------------------------------------------------------
    void CollisionSystem::ResolveEntityCollisions(EntityRegistry& registry,
                                                  ComponentManager& components)
    {
        std::vector<Entity> colliders;
        colliders.reserve(64);

        components.ForEach<CollisionComponent>(
            [&](Entity e, CollisionComponent&)
            {
                if (components.Has<TransformComponent>(e))
                    colliders.push_back(e);
            }
        );

        const std::size_t count = colliders.size();
        for (std::size_t i = 0; i < count; ++i)
        {
            Entity a = colliders[i];

            auto& colA = components.Get<CollisionComponent>(a);
            auto& trA  = components.Get<TransformComponent>(a);
            PhysicsComponent* physA =
                components.Has<PhysicsComponent>(a)
                ? &components.Get<PhysicsComponent>(a)
                : nullptr;

            SpriteComponent* spriteA =
                components.Has<SpriteComponent>(a)
                ? &components.Get<SpriteComponent>(a)
                : nullptr;

            float leftA, topA, rightA, bottomA;
            ComputeAABB(trA, colA, spriteA, leftA, topA, rightA, bottomA);

            for (std::size_t j = i + 1; j < count; ++j)
            {
                Entity b = colliders[j];

                auto& colB = components.Get<CollisionComponent>(b);
                auto& trB  = components.Get<TransformComponent>(b);
                PhysicsComponent* physB =
                    components.Has<PhysicsComponent>(b)
                    ? &components.Get<PhysicsComponent>(b)
                    : nullptr;

                SpriteComponent* spriteB =
                    components.Has<SpriteComponent>(b)
                    ? &components.Get<SpriteComponent>(b)
                    : nullptr;

                float leftB, topB, rightB, bottomB;
                ComputeAABB(trB, colB, spriteB, leftB, topB, rightB, bottomB);

                float overlapX = std::min(rightA,  rightB)  - std::max(leftA,  leftB);
                float overlapY = std::min(bottomA, bottomB) - std::max(topA,   topB);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                if (IsPlayerMonsterPair(a, b, components))
                {
                    const bool aIsPlayer = IsPlayer(a, components);
                
                    auto& playerTr  = aIsPlayer ? trA : trB;
                    auto& monsterTr = aIsPlayer ? trB : trA;
                
                    PhysicsComponent* playerPhys  = aIsPlayer ? physA : physB;
                    PhysicsComponent* monsterPhys = aIsPlayer ? physB : physA;
                
                    const float playerLeft   = aIsPlayer ? leftA   : leftB;
                    const float playerTop    = aIsPlayer ? topA    : topB;
                    const float playerRight  = aIsPlayer ? rightA  : rightB;
                    const float playerBottom = aIsPlayer ? bottomA : bottomB;
                
                    const float monsterLeft   = aIsPlayer ? leftB   : leftA;
                    const float monsterTop    = aIsPlayer ? topB    : topA;
                    const float monsterRight  = aIsPlayer ? rightB  : rightA;
                    const float monsterBottom = aIsPlayer ? bottomB : bottomA;
                
                    // -------------------------------------------------------------
                    // FEET-BASED TOP/BOTTOM CLASSIFICATION
                    //
                    // Since transforms are feet-anchored, use feet Y to detect whether
                    // the player is above the monster. This is more stable than using
                    // a tiny tolerance from monsterTop.
                    // -------------------------------------------------------------
                    const float playerFeetY  = aIsPlayer ? trA.y : trB.y;
                    const float monsterFeetY = aIsPlayer ? trB.y : trA.y;
                
                    constexpr float topContactFeetGap = 6.0f;
                    constexpr float belowTolerance    = 2.0f;
                
                    const bool playerAboveMonster =
                        playerFeetY < monsterFeetY - topContactFeetGap;
                
                    const bool playerBelowMonster =
                        playerTop >= monsterBottom - belowTolerance;
                
                    if (playerAboveMonster || playerBelowMonster)
                    {
                        if (Game::DebugOverlay::Get().GetConfig().logging.collision)
                        {
                            Game::DebugOverlay::Get().LogInfo(
                                "collision",
                                "Skipped top/bottom player-monster collision resolution: a=" +
                                std::to_string(a.id) + " b=" + std::to_string(b.id)
                            );
                        }
                
                        ComputeAABB(trA, colA, spriteA, leftA, topA, rightA, bottomA);
                        continue;
                    }
                
                    // -------------------------------------------------------------
                    // SIDE/BODY CONTACT ONLY
                    //
                    // Player should not be shoved by monsters.
                    // - If player runs into monster, stop player.
                    // - If monster runs into player, stop and move monster.
                    // - If ambiguous, bias toward moving monster, never player.
                    // -------------------------------------------------------------
                    const float playerCenterX  = (playerLeft + playerRight) * 0.5f;
                    const float monsterCenterX = (monsterLeft + monsterRight) * 0.5f;
                    const bool playerOnLeft    = playerCenterX < monsterCenterX;
                
                    const float playerVx  = playerPhys  ? playerPhys->vx  : 0.0f;
                    const float monsterVx = monsterPhys ? monsterPhys->vx : 0.0f;
                
                    const bool playerMovingIntoMonster =
                        (playerOnLeft  && playerVx  > 0.0f) ||
                        (!playerOnLeft && playerVx  < 0.0f);
                
                    const bool monsterMovingIntoPlayer =
                        (playerOnLeft  && monsterVx < 0.0f) ||
                        (!playerOnLeft && monsterVx > 0.0f);
                
                        // Player- and monster-initiated side contact should not feel symmetric.
                        // Player may get a tiny corrective push when THEY initiate contact.
                        // Monster should take the full correction when IT initiates contact,
                        // so the player is never visibly bulldozed.
                        
                        const float playerPush  = std::min(overlapX, 0.5f);
                        const float monsterPush = overlapX;
                        
                        if (playerMovingIntoMonster)
                        {
                            // Player initiated contact -> stop player with a tiny correction.
                            if (playerOnLeft)
                                playerTr.x -= playerPush;
                            else
                                playerTr.x += playerPush;
                        
                            if (playerPhys)
                                playerPhys->vx = 0.0f;
                        }
                        else if (monsterMovingIntoPlayer)
                        {
                            // Monster initiated contact -> fully move monster out, not player.
                            if (playerOnLeft)
                                monsterTr.x += monsterPush;
                            else
                                monsterTr.x -= monsterPush;
                        
                            if (monsterPhys)
                                monsterPhys->vx = 0.0f;
                        }
                        else
                        {
                            // Ambiguous overlap: bias toward moving monster, never player.
                            if (playerOnLeft)
                                monsterTr.x += monsterPush;
                            else
                                monsterTr.x -= monsterPush;
                        
                            if (monsterPhys)
                                monsterPhys->vx = 0.0f;
                        }
                
                    ComputeAABB(trA, colA, spriteA, leftA, topA, rightA, bottomA);
                    continue;
                }

                // -------------------------------------------------------------
                // Normal entity/entity collision resolution
                // -------------------------------------------------------------
                const float push = (overlapX < overlapY) ? overlapX * 0.5f
                                                         : overlapY * 0.5f;

                if (overlapX < overlapY)
                {
                    // Horizontal separation.
                    if (trA.x < trB.x)
                    {
                        trA.x -= push;
                        trB.x += push;
                    }
                    else
                    {
                        trA.x += push;
                        trB.x -= push;
                    }

                    if (physA) physA->vx = 0.0f;
                    if (physB) physB->vx = 0.0f;
                }
                else
                {
                    // Vertical separation.
                    if (trA.y < trB.y)
                    {
                        trA.y -= push;
                        trB.y += push;
                    }
                    else
                    {
                        trA.y += push;
                        trB.y -= push;
                    }

                    if (physA) physA->vy = 0.0f;
                    if (physB) physB->vy = 0.0f;
                }

                ComputeAABB(trA, colA, spriteA, leftA, topA, rightA, bottomA);
            }
        }
    }

    // -------------------------------------------------------------------------
    // AABB CONSTRUCTION (pivot-at-feet aware)
    // -------------------------------------------------------------------------
    void CollisionSystem::ComputeAABB(const TransformComponent& transform,
                                      const CollisionComponent& col,
                                      const SpriteComponent* /*sprite*/,
                                      float& left, float& top,
                                      float& right, float& bottom) const
    {
        //
        // FEET-ANCHORED COLLISION MODEL
        //
        // transform.x = world-space feet X
        // transform.y = world-space feet Y
        //
        // CollisionComponent:
        //   width, height   = collider size in pixels
        //   offsetX, offsetY = offset from FEET (not sprite pivot)
        //
        // Final AABB:
        //   left   = feetX + offsetX
        //   right  = left + width
        //   bottom = feetY + offsetY
        //   top    = bottom - height
        //

        const float feetX = transform.x;
        const float feetY = transform.y;

        // Bottom-left corner of the collider
        const float boxLeft   = feetX + col.offsetX;
        const float boxBottom = feetY + col.offsetY;

        left   = boxLeft;
        right  = boxLeft + col.width;

        bottom = boxBottom;
        top    = boxBottom - col.height;
    }

} // namespace ECS