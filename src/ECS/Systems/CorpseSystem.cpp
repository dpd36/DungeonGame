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

#include "ECS/Systems/CorpseSystem.h"

#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/CorpseComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/FacingComponent.h"

#include "Engine/Resources/SpriteDataLoader.h"
#include "Engine/Rendering/Direction.h"
#include "Engine/Core/Logging/Log.h"

namespace ECS
{

void CorpseSystem::Update(EntityRegistry& registry,
                          ComponentManager& components,
                          float dt)
{
    components.ForEach<PlayerStateComponent>(
        [&](Entity e, PlayerStateComponent& state)
        {
            // Only process entities whose death animation has finished
            if (state.state != PlayerState::DeadFinished)
                return;

            // Must have corpse metadata + transform
            if (!components.Has<CorpseComponent>(e) ||
                !components.Has<TransformComponent>(e))
                return;

            auto& corpseData = components.Get<CorpseComponent>(e);
            auto& tr         = components.Get<TransformComponent>(e);

            // ------------------------------------------------------------
            // Spawn corpse entity
            // ------------------------------------------------------------
            Entity corpse = registry.Create();

            // Copy transform
            components.Add<TransformComponent>(corpse, tr);

            // ------------------------------------------------------------
            // Create corpse sprite
            // ------------------------------------------------------------
            SpriteComponent sprite{};

            // SpriteDataLoader requires a root path; corpseData.spriteData
            // is already parsed JSON, so we pass empty root.
            Game::SpriteDataLoader loader(&m_textureManager, "");

            auto animations = loader.LoadSpriteData(corpseData.spriteData);

            sprite.animations       = animations;
            sprite.currentAnimation = corpseData.animation;

            if (sprite.animations.count(sprite.currentAnimation))
                sprite.sheet = &sprite.animations[sprite.currentAnimation];
            else
                sprite.sheet = nullptr;

            sprite.currentFrame = 0;
            sprite.frameTimer   = 0.0f;

            components.Add<SpriteComponent>(corpse, sprite);

            // ------------------------------------------------------------
            // Apply directional corpse animation
            // ------------------------------------------------------------
            if (components.Has<FacingComponent>(e))
            {
                auto& face = components.Get<FacingComponent>(e);
                components.Add<FacingComponent>(corpse, face);

                auto& corpseSprite = components.Get<SpriteComponent>(corpse);

                std::string anim =
                    (face.dir == Game::Direction::East)
                    ? corpseData.animation + "_east"
                    : corpseData.animation + "_west";

                if (corpseSprite.animations.count(anim))
                {
                    corpseSprite.currentAnimation = anim;
                    corpseSprite.sheet = &corpseSprite.animations[anim];
                }
            }

            Log::Debug("CorpseSystem: Spawned corpse entity " +
                       std::to_string(corpse.id) +
                       " from dead entity " +
                       std::to_string(e.id));

            // ------------------------------------------------------------
            // Destroy original entity
            // ------------------------------------------------------------
            registry.Destroy(e);
        }
    );
}

} // namespace ECS
