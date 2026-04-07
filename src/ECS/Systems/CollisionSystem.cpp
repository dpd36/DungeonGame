#include "ECS/Systems/CollisionSystem.h"
#include "ECS/Components/SpriteComponent.h"
#include "Game/World/Tilemap.h"
#include "Engine/Resources/TilesetRegistry.h"

#include <algorithm>
#include <cmath>
#include <iostream>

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
    // TILE COLLISION (world-space sampling)
    // -------------------------------------------------------------------------
    void CollisionSystem::ResolveTileCollisions(Entity,
                                                TransformComponent& transform,
                                                PhysicsComponent* phys,
                                                const CollisionComponent& col,
                                                const SpriteComponent* sprite)
    {
        float left, top, right, bottom;
        ComputeAABB(transform, col, sprite, left, top, right, bottom);

        std::cout << "AABB: L=" << left
          << " T=" << top
          << " R=" << right
          << " B=" << bottom
          << "  Transform=(" << transform.x << "," << transform.y << ")"
          << std::endl;
    

        // Determine which tilemap the entity is in (by world position).
        const float feetX = 0.5f * (left + right);
        const float feetY = bottom;

        std::cout << "Feet sample: (" << feetX << "," << feetY << ")" << std::endl;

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
            return;

        // Get tileset metadata from TilesetRegistry.
        const Game::Tileset& ts = Game::TilesetRegistry::GetMetadata(map->tilesetId);

        const int tileW = ts.tileWidth;
        const int tileH = ts.tileHeight;

        int minTileX = static_cast<int>(std::floor(left   / tileW));
        int maxTileX = static_cast<int>(std::floor(right  / tileW));
        int minTileY = static_cast<int>(std::floor(top    / tileH));
        int maxTileY = static_cast<int>(std::floor(bottom / tileH));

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

                if (!m_collision->IsSolidAtWorld(0, worldX, worldY))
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

                float push = (overlapX < overlapY) ? overlapX * 0.5f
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
    // AABB CONSTRUCTION
    // -------------------------------------------------------------------------
    void CollisionSystem::ComputeAABB(const TransformComponent& transform,
                                      const CollisionComponent& col,
                                      const SpriteComponent* sprite,
                                      float& left, float& top,
                                      float& right, float& bottom) const
    {
        // Default: treat Transform as the collider origin directly if no sprite.
        float originX = transform.x;
        float originY = transform.y;

        if (sprite && sprite->sheet)
        {
            // Visual frame size in source pixels.
            const float frameW = static_cast<float>(sprite->sheet->frameWidth);
            const float frameH = static_cast<float>(sprite->sheet->frameHeight);

            const float scaledW = frameW * sprite->scaleX;
            const float scaledH = frameH * sprite->scaleY;

            // Visual top-left of the sprite in world space, given pivot.
            const float visualLeft = transform.x - scaledW * sprite->pivotX;
            const float visualTop  = transform.y - scaledH * sprite->pivotY;

            originX = visualLeft;
            originY = visualTop;
        }

        const float boxX = originX + col.offsetX;
        const float boxY = originY + col.offsetY;

        left   = boxX;
        top    = boxY;
        right  = boxX + col.width;
        bottom = boxY + col.height;
    }
}
