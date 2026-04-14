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
 * PLATFORM EDGE CONSISTENCY (SCRUM-222)
 * -------------------------------------
 * To avoid asymmetric behavior when walking off platform edges (hovering on
 * one side, falling on the other), the grounding sample uses:
 *   • X: the collision AABB horizontal center (true feet X in collision space)
 *   • Y: the bottom of the collision AABB (collision feet Y)
 *
 * This keeps grounding symmetric and prevents tiles behind/under other
 * entities (e.g., monsters) from incorrectly grounding the player.
 *
 * PLAYER–MONSTER GROUNDING (OPTION A, SCRUM-197)
 * ----------------------------------------------
 * Design rule for monsters:
 *   • Monsters must NEVER act as ground.
 *   • Player standing on a monster’s head is always treated as airborne.
 *   • Entity–entity collisions between player and monster:
 *       - Only perform horizontal separation.
 *       - Never modify PhysicsComponent::vy.
 *       - Never set PhysicsComponent::isGrounded.
 *   • Only tiles (via tile collision + final grounding reconciliation)
 *     are allowed to set isGrounded.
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

        // 4) Final tile-only grounding reconciliation for players.
        //
        // Grounding sample:
        //   • X: collision AABB horizontal center (true feet X)
        //   • Y: collision AABB bottom + 1 (collision feet Y)
        //
        // Monsters never contribute to grounding; only tiles can set isGrounded.
        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag&)
            {
                if (!components.Has<PhysicsComponent>(e) ||
                    !components.Has<TransformComponent>(e) ||
                    !components.Has<CollisionComponent>(e))
                {
                    return;
                }

                auto& phys       = components.Get<PhysicsComponent>(e);
                auto& transform  = components.Get<TransformComponent>(e);
                auto& col        = components.Get<CollisionComponent>(e);
                SpriteComponent* sprite =
                    components.Has<SpriteComponent>(e)
                    ? &components.Get<SpriteComponent>(e)
                    : nullptr;

                float left, top, right, bottom;
                ComputeAABB(transform, col, sprite, left, top, right, bottom);

                const float feetSampleX = 0.5f * (left + right);
                const float feetSampleY = bottom + 1.0f;

                const int playerFeetX = static_cast<int>(feetSampleX);
                const int playerFeetY = static_cast<int>(feetSampleY);

                bool groundedOnTile = false;
                for (std::size_t layer = 0; layer < 3; ++layer)
                {
                    if (m_collision->IsSolidAtWorld(layer, playerFeetX, playerFeetY))
                    {
                        groundedOnTile = true;
                        break;
                    }
                }

                // Tiles are the only source of grounded here.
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
        // PASS 1: Vertical resolution (corrected)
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

                const bool movingDownIntoTile =
                    (phys && phys->vy > 0.0f && bottom - phys->vy <= tileTop);

                const bool movingUpIntoTile =
                    (phys && phys->vy < 0.0f && top - phys->vy >= tileBottom);

                if (movingDownIntoTile)
                {
                    // Landing on tile
                    transform.y -= overlapY;
                    phys->vy = 0.0f;
                    groundedThisFrame = true;
                }
                else if (movingUpIntoTile)
                {
                    // Hitting ceiling
                    transform.y += overlapY;
                    phys->vy = 0.0f;
                }

                // If neither condition is true, this was a SIDE collision.
                // Do NOT apply vertical resolution.

                ComputeAABB(transform, col, sprite, left, top, right, bottom);
            }
        }

        // ---------------------------------------------------------------------
        // PASS 2: Horizontal resolution (corrected)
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

                float newX;

                if (left < tileLeft)
                    newX = transform.x - overlapX;
                else
                    newX = transform.x + overlapX;

                bool blocked = false;
                for (std::size_t layer = 0; layer < 3; ++layer)
                {
                    if (m_collision->IsSolidAtWorld(layer,
                                                    static_cast<int>(newX),
                                                    static_cast<int>(transform.y)))
                    {
                        blocked = true;
                        break;
                    }
                }

                if (!blocked)
                {
                    transform.x = newX;
                    if (phys) phys->vx = 0.0f;
                }
                else
                {
                    // Skip horizontal resolution entirely — prevents corner wedge.
                }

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

                const float overlapX = std::min(rightA,  rightB)  - std::max(leftA,  leftB);
                const float overlapY = std::min(bottomA, bottomB) - std::max(topA,   topB);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                // -------------------------------------------------------------
                // SPECIAL CASE: player vs monster
                //
                // Option A behavior:
                //   • Monsters must NEVER act as ground.
                //   • Player standing on a monster’s head is always treated as airborne.
                //   • Only tiles may set isGrounded.
                //   • Overlap resolution:
                //       - Prefer horizontal: player pushes monster away.
                //       - If horizontal resolution is blocked/insufficient, fall back
                //         to vertical separation so the player is never stuck on top.
                // -------------------------------------------------------------
                if (IsPlayerMonsterPair(a, b, components))
                {
                    const bool aIsPlayer = IsPlayer(a, components);

                    auto& playerTr   = aIsPlayer ? trA : trB;
                    auto& monsterTr  = aIsPlayer ? trB : trA;
                    auto& playerCol  = aIsPlayer ? colA : colB;
                    auto& monsterCol = aIsPlayer ? colB : colA;
                    PhysicsComponent* playerPhys  = aIsPlayer ? physA : physB;
                    PhysicsComponent* monsterPhys = aIsPlayer ? physB : physA;

                    float pLeft, pTop, pRight, pBottom;
                    float mLeft, mTop, mRight, mBottom;
                    ComputeAABB(playerTr,  playerCol,  aIsPlayer ? spriteA : spriteB,
                                pLeft, pTop, pRight, pBottom);
                    ComputeAABB(monsterTr, monsterCol, aIsPlayer ? spriteB : spriteA,
                                mLeft, mTop, mRight, mBottom);

                    const float overlapX = std::min(pRight,  mRight)  - std::max(pLeft,  mLeft);
                    const float overlapY = std::min(pBottom, mBottom) - std::max(pTop,   mTop);

                    if (overlapX <= 0.0f || overlapY <= 0.0f)
                        continue;

                    constexpr float verticalTolerance = 2.0f;
                    const bool playerAboveMonster =
                        (pBottom <= mTop + verticalTolerance);

                    // Monsters never act as ground.
                    if (playerPhys && playerAboveMonster)
                    {
                        playerPhys->isGrounded = false;
                    }

                    // 1) Try horizontal: player pushes monster away.
                    bool resolvedHorizontally = false;
                    if (overlapX < overlapY)
                    {
                        if (playerTr.x < monsterTr.x)
                        {
                            monsterTr.x += overlapX;
                        }
                        else
                        {
                            monsterTr.x -= overlapX;
                        }

                        if (monsterPhys)
                            monsterPhys->vx = 0.0f;

                        resolvedHorizontally = true;
                    }

                    // 2) If horizontal is not the smaller axis (or not enough to free),
                    //    fall back to vertical separation so the player never gets stuck
                    //    on top of one or more monsters in a corner.
                    if (!resolvedHorizontally)
                    {
                        if (playerAboveMonster)
                        {
                            // Push player up, monster down, but do NOT ground the player.
                            playerTr.y -= overlapY * 0.5f;
                            monsterTr.y += overlapY * 0.5f;

                            if (playerPhys)
                                playerPhys->vy = std::min(playerPhys->vy, 0.0f); // no upward boost
                            if (monsterPhys)
                                monsterPhys->vy = 0.0f;
                        }
                        else
                        {
                            // Player below monster (rare) – just separate symmetrically.
                            if (playerTr.y < monsterTr.y)
                            {
                                playerTr.y -= overlapY * 0.5f;
                                monsterTr.y += overlapY * 0.5f;
                            }
                            else
                            {
                                playerTr.y += overlapY * 0.5f;
                                monsterTr.y -= overlapY * 0.5f;
                            }

                            if (playerPhys)  playerPhys->vy  = 0.0f;
                            if (monsterPhys) monsterPhys->vy = 0.0f;
                        }
                    }

                    // Do not set isGrounded here; tiles own grounding.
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
