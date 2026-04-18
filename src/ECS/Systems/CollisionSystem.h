#pragma once

/**
 * ============================================================================
 * @file CollisionSystem.h
 * @brief Resolves tile and entity collisions using TilemapCollision oracle.
 *
 * OVERVIEW
 * --------
 * CollisionSystem performs fixed-step collision resolution using world-space
 * sampling. It queries TilemapCollision for solidity, friction, and slope
 * metadata. It does NOT depend on Tilemap or Tileset directly.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Reset PhysicsComponent::isGrounded each fixed step
 * • Resolve tile collisions using TilemapCollision::IsSolidAtWorld()
 * • Resolve entity–entity collisions (AABB vs AABB)
 * • Construct AABBs using Transform + CollisionComponent + SpriteComponent
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • World/chunk lookup (WorldGrid)
 * • Tile metadata (Tileset)
 * • Physics integration (PhysicsMovementSystem)
 * • Friction/slope behavior (PhysicsPostSystem)
 * • Rendering or animation
 *
 * SPRITE VS COLLISION SPACE
 * -------------------------
 * • TransformComponent represents the entity's world-space anchor point.
 * • SpriteComponent defines visual pivot, scale, and frame size.
 * • CollisionComponent defines the collision box relative to the *visual*
 *   top-left of the sprite.
 *
 * CollisionSystem converts:
 *      Transform (pivot-space)
 *          → Sprite visual top-left (via SpriteComponent)
 *          → Collision AABB (via CollisionComponent)
 *
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "Engine/Physics/TilemapCollision.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/SpriteComponent.h"

namespace ECS
{
    class CollisionSystem : public System
    {
    public:
        CollisionSystem()
            : System(SystemPhase::Fixed) {}

        /**
         * @brief Assign the TilemapCollision oracle used for tile queries.
         */
        void SetCollisionOracle(const Game::TilemapCollision* oracle)
        {
            m_collision = oracle;
        }

        /**
         * @brief Perform tile and entity collision resolution.
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        const Game::TilemapCollision* m_collision = nullptr;

        /**
         * @brief Resolve collisions between an entity and solid tiles.
         *
         * Tile collisions do not require SpriteComponent; offsets in
         * CollisionComponent are authored to match the visual footprint.
         */
        void ResolveTileCollisions(Entity e,
                                   TransformComponent& transform,
                                   PhysicsComponent* phys,
                                   const CollisionComponent& col,
                                   const SpriteComponent* sprite);

        /**
         * @brief Resolve AABB vs AABB collisions between entities.
         *
         * Entity–entity collisions *do* use SpriteComponent to align
         * collision boxes with visual pivots and scale.
         */
        void ResolveEntityCollisions(EntityRegistry& registry,
                                     ComponentManager& components);

        /**
         * @brief Resolve vertical fall-onto overlap by converting it into
         *        mass-based horizontal push-aside.
         *
         * Returns true if the pair was handled and no further entity/entity
         * resolution should run for this pair.
         */
        bool ResolveFallPushAside(TransformComponent& trA,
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
                                float& rightB, float& bottomB) const;

        /**
         * @brief Compute world-space AABB for an entity.
         *
         * @param transform  TransformComponent (pivot-space position)
         * @param col        CollisionComponent (offset + size)
         * @param sprite     Optional SpriteComponent (pivot + scale + frame size)
         * @param left       Output: AABB left
         * @param top        Output: AABB top
         * @param right      Output: AABB right
         * @param bottom     Output: AABB bottom
         *
         * If sprite is provided, the AABB is aligned to the sprite's visual
         * top-left (derived from pivot + scale + frame size). Otherwise,
         * transform.x/y are treated as the collision origin directly.
         */
        void ComputeAABB(const TransformComponent& transform,
                         const CollisionComponent& col,
                         const SpriteComponent* sprite,
                         float& left, float& top,
                         float& right, float& bottom) const;
    };
}
