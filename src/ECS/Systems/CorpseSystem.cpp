/**
 * ============================================================================
 * @file CorpseSystem.cpp
 * @brief Spawns corpse entities when death animations finish.
 *
 * OVERVIEW
 * --------
 * CorpseSystem listens for entities whose PlayerState transitions to
 * DeadFinished. When detected, it spawns a corpse entity using the
 * CorpseComponent metadata and destroys the original entity.
 *
 * This system performs NO file I/O. SpriteDataLoader is used only to
 * convert already‑loaded corpse sprite JSON into animation maps.
 *
 * ============================================================================
 */

#include "CorpseSystem.h"

#include <vector>

#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/CorpseComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/PhysicsComponent.h"

#include "Engine/Rendering/Direction.h"
#include "Engine/Rendering/SpriteSheetCache.h"
#include "Engine/Core/Logging/Log.h"

#include "Game/System/SystemLoader/LoadSpriteData.h"

namespace ECS
{
    static Game::Direction::Type ToHorizontal(Game::Direction::Type dir)
    {
        using D = Game::Direction::Type;

        switch (dir)
        {
            case D::NorthEast:
            case D::East:
            case D::SouthEast:
                return D::East;

            case D::NorthWest:
            case D::West:
            case D::SouthWest:
                return D::West;

            default:
                return D::East;
        }
    }

    void CorpseSystem::Update(EntityRegistry& registry,
                            ComponentManager& components,
                            float dt)
    {
        (void)dt;

        std::vector<Entity> toDestroy;

        components.ForEach<PlayerStateComponent>(
            [&](Entity e, PlayerStateComponent& state)
            {
                if (state.state != PlayerState::DeadFinished)
                    return;

                if (!components.Has<CorpseComponent>(e) ||
                    !components.Has<TransformComponent>(e))
                {
                    return;
                }

                auto& corpseData = components.Get<CorpseComponent>(e);

                if (corpseData.spawned)
                    return;
                
                auto& tr         = components.Get<TransformComponent>(e);

                const Game::EntityDataEntry* entry =
                    m_entityIndex.Get(corpseData.spriteID);

                if (!entry)
                {
                    Log::Error("CorpseSystem",
                            "No EntityDataEntry found for corpse spriteID '%s'",
                            corpseData.spriteID.c_str());
                    return;
                }

                const auto& sheetMap = Game::GetSheetsForEntity(entry->id);
                if (sheetMap.empty())
                {
                    Log::Error("CorpseSystem",
                            "No cached sprite sheets found for corpse spriteID '%s' (entity id %d)",
                            corpseData.spriteID.c_str(),
                            entry->id);
                    return;
                }

                Entity corpse = registry.Create();

                // Copy transform
                components.Add<TransformComponent>(corpse, tr);

                // Give the corpse collision so it can land on the ground if spawned airborne.
                if (components.Has<CollisionComponent>(e))
                {
                    auto corpseCollision = components.Get<CollisionComponent>(e);
                    corpseCollision.isSolid = false;
                    corpseCollision.isTrigger = false;
                    corpseCollision.knockbackEnabled = false;
                    corpseCollision.knockbackStrength = 0.0f;
                    components.Add<CollisionComponent>(corpse, corpseCollision);
                }

                // Give the corpse physics so gravity can pull it down if the entity died midair.
                // Start from rest so the corpse lands on the nearest platform instead of
                // inheriting a large downward velocity and skipping through it.
                if (components.Has<PhysicsComponent>(e))
                {
                    auto corpsePhys = components.Get<PhysicsComponent>(e);
                    corpsePhys.ax = 0.0f;
                    corpsePhys.ay = 0.0f;
                    corpsePhys.vx = 0.0f;
                    corpsePhys.vy = 0.0f;
                    corpsePhys.gravityEnabled = true;
                    corpsePhys.isGrounded = false;
                    components.Add<PhysicsComponent>(corpse, corpsePhys);
                }

                Game::Direction::Type corpseDir = Game::Direction::East;

                if (components.Has<PlayerStateComponent>(e))
                {
                    const auto& state = components.Get<PlayerStateComponent>(e);
                    corpseDir = ToHorizontal(state.deathFacing);
                }
                
                if (components.Has<FacingComponent>(e))
                {
                    auto face = components.Get<FacingComponent>(e);
                    face.dir = corpseDir;
                    face.previousDir = corpseDir;
                    face.justChangedDirection = false;
                    face.turnTimer = 0.0f;
                    components.Add<FacingComponent>(corpse, face);
                }

                SpriteComponent sprite{};

                if (components.Has<SpriteComponent>(e))
                {
                    const auto& sourceSprite = components.Get<SpriteComponent>(e);

                    sprite.scaleX = sourceSprite.scaleX;
                    sprite.scaleY = sourceSprite.scaleY;
                    sprite.rotation = sourceSprite.rotation;
                    sprite.pivotX = sourceSprite.pivotX;
                    sprite.pivotY = sourceSprite.pivotY;
                    sprite.feetOffsetFromBottom = sourceSprite.feetOffsetFromBottom;
                }

                // Bind cached animations exactly like EntityLoader does
                for (const auto& [animName, sheetName] : sheetMap)
                {
                    const Game::SpriteSheet* sheet =
                        Game::SpriteSheetCache::Get(sheetName);

                    if (sheet)
                        sprite.animations[animName] = *sheet;
                }

                const std::string directionalAnim =
                    (corpseDir == Game::Direction::East)
                    ? corpseData.animation + "_east"
                    : corpseData.animation + "_west";

                if (sprite.animations.count(directionalAnim))
                {
                    sprite.currentAnimation = directionalAnim;
                    sprite.sheet = &sprite.animations[directionalAnim];
                }
                else if (sprite.animations.count(corpseData.animation))
                {
                    sprite.currentAnimation = corpseData.animation;
                    sprite.sheet = &sprite.animations[corpseData.animation];
                }
                else
                {
                    Log::Error("CorpseSystem",
                            "Corpse animation '%s' not found for spriteID '%s'",
                            directionalAnim.c_str(),
                            corpseData.spriteID.c_str());
                    return;
                }

                sprite.lastAnimation = "";
                sprite.currentFrame  = 0;
                sprite.frameTimer    = 0.0f;
                
                if (components.Has<SpriteComponent>(e))
                {
                    components.Remove<SpriteComponent>(e);
                }
                
                components.Add<SpriteComponent>(corpse, sprite);
                
                auto& storedSprite = components.Get<SpriteComponent>(corpse);
                
                if (!storedSprite.currentAnimation.empty() &&
                    storedSprite.animations.count(storedSprite.currentAnimation))
                {
                    storedSprite.sheet = &storedSprite.animations[storedSprite.currentAnimation];
                    storedSprite.lastAnimation = storedSprite.currentAnimation;
                }
                else
                {
                    storedSprite.sheet = nullptr;
                }
                
                Log::Debug("CorpseSystem: Spawned corpse entity " +
                           std::to_string(corpse.id) +
                           " from dead entity " +
                           std::to_string(e.id));
                
                corpseData.spawned = true;
                
                // Remove old gameplay interaction so the original entity cannot be collided with
                if (components.Has<CollisionComponent>(e))
                {
                    components.Remove<CollisionComponent>(e);
                }
                
                if (components.Has<HurtboxComponent>(e))
                {
                    components.Remove<HurtboxComponent>(e);
                }
                
                if (components.Has<HitboxComponent>(e))
                {
                    components.Remove<HitboxComponent>(e);
                }
                
                // Optional: stop any lingering physics motion on the original
                if (components.Has<PhysicsComponent>(e))
                {
                    components.Remove<PhysicsComponent>(e);
                }
                
                toDestroy.push_back(e);
            }
        );
 
        for (Entity e : toDestroy)
            registry.Destroy(e);

        components.ForEach<SpriteComponent>(
            [&](Entity, SpriteComponent& sprite)
            {
                if (!sprite.currentAnimation.empty() &&
                    sprite.animations.count(sprite.currentAnimation))
                {
                    sprite.sheet = &sprite.animations[sprite.currentAnimation];
                }
                else
                {
                    sprite.sheet = nullptr;
                }
            }
        );
    }
}