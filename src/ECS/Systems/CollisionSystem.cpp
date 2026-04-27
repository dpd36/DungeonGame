#include "CollisionSystem.h"
#include "ECS/Components/SpriteComponent.h"
#include "Game/World/Tilemap.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Core/Logging/Log.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"
#include "ECS/Components/MovementModeComponent.h"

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

        bool IsFallingOnto(const float topA, const float bottomA,
                           const float topB, const float bottomB,
                           const PhysicsComponent* physA,
                           const PhysicsComponent* physB)
        {
        constexpr float verticalTolerance = 2.0f;

        const bool aAboveB = bottomA <= topB + verticalTolerance;
        const bool bAboveA = bottomB <= topA + verticalTolerance;

        const bool aAirborneFalling = physA && !physA->isGrounded && physA->vy > 0.0f;
        const bool bAirborneFalling = physB && !physB->isGrounded && physB->vy > 0.0f;

        return (aAboveB && aAirborneFalling) || (bAboveA && bAirborneFalling);
        }

        constexpr float MIN_GROUND_SUPPORT_PX = 6.0f;

        bool HasEnoughGroundSupport(float overlapX, float boxWidth)
        {
            const float requiredSupport = std::min(MIN_GROUND_SUPPORT_PX, boxWidth * 0.35f);
            return overlapX >= requiredSupport;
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
        [&](Entity e, PhysicsComponent& phys)
        {
            phys.isGrounded = false;

            if (components.Has<MovementModeComponent>(e))
            {
                const auto& mode = components.Get<MovementModeComponent>(e);
                if (mode.mode == MovementMode::Flying ||
                    mode.mode == MovementMode::Hovering)
                {
                    phys.isGrounded = false;
                }
            }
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
    
                if (components.Has<MovementModeComponent>(e))
                {
                    const auto& mode = components.Get<MovementModeComponent>(e);
                    if (mode.mode == MovementMode::Flying ||
                        mode.mode == MovementMode::Hovering)
                    {
                        if (phys)
                            phys->isGrounded = false;
                        return;
                    }
                }
    
                SpriteComponent* sprite =
                    components.Has<SpriteComponent>(e)
                    ? &components.Get<SpriteComponent>(e)
                    : nullptr;
    
                ResolveTileCollisions(e, transform, phys, col, sprite);
        }
    );

    // 3) Entity–entity collisions.
    ResolveEntityCollisions(registry, components);

    // 4) Reviewer-requested final tile-only grounding reconciliation for players.
    components.ForEach<PlayerTag>(
        [&](Entity e, PlayerTag&)
        {
            if (!components.Has<PhysicsComponent>(e) ||
                !components.Has<TransformComponent>(e))
            {
                return;
            }

            auto& phys = components.Get<PhysicsComponent>(e);
            auto& transform = components.Get<TransformComponent>(e);

            if (components.Has<MovementModeComponent>(e))
            {
                const auto& mode = components.Get<MovementModeComponent>(e);
                if (mode.mode == MovementMode::Flying ||
                    mode.mode == MovementMode::Hovering)
                {
                    phys.isGrounded = false;
                    return;
                }
            }

            const int playerFeetX = static_cast<int>(transform.x);
            const int playerFeetY = static_cast<int>(transform.y + 1.0f);

            bool groundedOnTile = false;
            for (std::size_t layer = 0; layer < 3; ++layer)
            {
                if (m_collision->IsSolidAtWorld(layer, playerFeetX, playerFeetY))
                {
                    groundedOnTile = true;
                    break;
                }
            }

            phys.isGrounded = groundedOnTile;
        }
    );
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
        float left, top, right, bottom;
        ComputeAABB(transform, col, sprite, left, top, right, bottom);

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

        if (!map)
        {
            Log::Error("collision",
                "NO TILEMAP at world pos (%.1f, %.1f)", feetX, feetY);
            return;
        }

        const Game::Tileset& ts = Game::TilesetRegistry::GetMetadata(map->tilesetId);

        const int tileW = ts.tileWidth;
        const int tileH = ts.tileHeight;

        int minTileX = static_cast<int>(std::floor(left   / tileW));
        int maxTileX = static_cast<int>(std::floor(right  / tileW));
        int minTileY = static_cast<int>(std::floor(top    / tileH));
        int maxTileY = static_cast<int>(std::floor(bottom / tileH));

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

                const float tileLeft   = static_cast<float>(worldX);
                const float tileRight  = tileLeft + tileW;
                const float tileTop    = static_cast<float>(worldY);
                const float tileBottom = tileTop + tileH;

                const float overlapX = std::min(right,  tileRight)  - std::max(left,  tileLeft);
                const float overlapY = std::min(bottom, tileBottom) - std::max(top,   tileTop);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                if (phys && phys->vy > 0.0f)
                {
                    if (!HasEnoughGroundSupport(overlapX, col.width))
                        continue;
                
                    transform.y -= overlapY;
                    phys->vy = 0.0f;
                    groundedThisFrame = true;
                }
                else if (phys && phys->vy < 0.0f)
                {
                    if (overlapX < overlapY)
                        continue;
                
                    transform.y += overlapY;
                    phys->vy = 0.0f;
                }
                else
                {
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

                ComputeAABB(transform, col, sprite, left, top, right, bottom);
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

                const float tileLeft   = static_cast<float>(worldX);
                const float tileRight  = tileLeft + tileW;
                const float tileTop    = static_cast<float>(worldY);
                const float tileBottom = tileTop + tileH;

                const float overlapX = std::min(right,  tileRight)  - std::max(left,  tileLeft);
                const float overlapY = std::min(bottom, tileBottom) - std::max(top,   tileTop);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                if (overlapX >= overlapY)
                    continue;

                if (left < tileLeft)
                    transform.x -= overlapX;
                else
                    transform.x += overlapX;

                if (phys)
                    phys->vx = 0.0f;

                ComputeAABB(transform, col, sprite, left, top, right, bottom);
            }
        }

        if (phys)
            phys->isGrounded = groundedThisFrame;
    }

    bool CollisionSystem::ResolveFallPushAside(TransformComponent& trA,
                                               TransformComponent& trB,
                                               PhysicsComponent* physA,
                                               PhysicsComponent* physB,
                                               const CollisionComponent& colA,
                                               const CollisionComponent& colB,
                                               const SpriteComponent* spriteA,
                                               const SpriteComponent* spriteB,
                                               float& leftA, float& topA,
                                               float& rightA, float& bottomA,
                                               float& leftB, float& topB,
                                               float& rightB, float& bottomB) const
    {
        const float overlapX = std::min(rightA,  rightB)  - std::max(leftA,  leftB);
        const float overlapY = std::min(bottomA, bottomB) - std::max(topA,   topB);

        if (overlapX <= 0.0f || overlapY <= 0.0f)
            return false;

        if (!IsFallingOnto(topA, bottomA, topB, bottomB, physA, physB))
            return false;

        // Direction is deterministic and matches acceptance criteria.
        const float dir = (trA.x >= trB.x) ? 1.0f : -1.0f;

        constexpr float FALL_PUSH_SCALE = 1.5f;
        const float pushAmount = std::max(overlapY * FALL_PUSH_SCALE, 2.0f);

        const float massA = (physA && physA->mass > 0.0f) ? physA->mass : 1.0f;
        const float massB = (physB && physB->mass > 0.0f) ? physB->mass : 1.0f;
        const float totalMass = massA + massB;

        const float moveA = pushAmount * (massB / totalMass);
        const float moveB = pushAmount * (massA / totalMass);

        trA.x += dir * moveA;
        trB.x -= dir * moveB;

        // Prevent immediate re-penetration and upward bounce.
        // Entity/entity vertical overlap must never ground either side.
        if (physA)
        {
            physA->vx = 0.0f;
            physA->vy = std::min(physA->vy, 0.0f);
            physA->isGrounded = false;
        }

        if (physB)
        {
            physB->vx = 0.0f;
            physB->vy = std::min(physB->vy, 0.0f);
            physB->isGrounded = false;
        }

        ComputeAABB(trA, colA, spriteA, leftA, topA, rightA, bottomA);
        ComputeAABB(trB, colB, spriteB, leftB, topB, rightB, bottomB);

        return true;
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
            
                // -------------------------------------------------------------
                // Skip non-solid / trigger entity-entity pairs
                // -------------------------------------------------------------
                if (!colA.isSolid || !colB.isSolid)
                    continue;
                
                if (colA.isTrigger || colB.isTrigger)
                    continue;
                
                // -------------------------------------------------------------
                // Enemy ↔ enemy collision is intentionally non-solid.
                //
                // Enemy crowding is handled by AISeparationSystem. Hard resolving
                // enemy/enemy bodies here causes patrol deadlocks, sliding, pushing,
                // and jitter.
                // -------------------------------------------------------------
                if (IsMonster(a, components) && IsMonster(b, components))
                    continue;

                // Player ↔ monster body collision is intentionally non-solid.
                // Combat is handled by Hitbox/Hurtbox systems.
                // Hard body resolution here causes wedging/jitter when a monster pushes
                // the player into tile geometry.
                if (IsPlayerMonsterPair(a, b, components))
                    continue;    
                
                float leftB, topB, rightB, bottomB;
                ComputeAABB(trB, colB, spriteB, leftB, topB, rightB, bottomB);

                const float overlapX = std::min(rightA,  rightB)  - std::max(leftA,  leftB);
                const float overlapY = std::min(bottomA, bottomB) - std::max(topA,   topB);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                if (ResolveFallPushAside(trA, trB,
                                         physA, physB,
                                         colA, colB,
                                         spriteA, spriteB,
                                         leftA, topA, rightA, bottomA,
                                         leftB, topB, rightB, bottomB))
                {
                    continue;
                }

                // -------------------------------------------------------------
                // Normal entity/entity collision resolution
                // -------------------------------------------------------------
                const float push = (overlapX < overlapY) ? overlapX * 0.5f
                                                         : overlapY * 0.5f;

                if (overlapX < overlapY)
                {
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
        const float feetX = transform.x;
        const float feetY = transform.y;

        const float boxLeft   = feetX + col.offsetX;
        const float boxBottom = feetY + col.offsetY;

        left   = boxLeft;
        right  = boxLeft + col.width;

        bottom = boxBottom;
        top    = boxBottom - col.height;
    }

} // namespace ECS