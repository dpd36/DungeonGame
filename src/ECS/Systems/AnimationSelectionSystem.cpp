/**
 * ============================================================================
 * @file AnimationSelectionSystem.cpp
 * @brief Selects the correct animation for an entity based on FSM state
 *        and facing direction. This system chooses *which* animation to play.
 *
 * OVERVIEW
 * --------
 * AnimationSelectionSystem determines the correct animation name for an entity
 * based on its PlayerState and Facing direction. It does NOT advance frames or
 * modify SpriteSheet metadata — AnimationSystem owns playback.
 *
 * DEATH PIPELINE
 * --------------
 * PlayerState::Dead:
 *      → Select "death_<dir>" animation.
 *
 * PlayerState::DeadFinished:
 *      → This system does nothing.
 *      → AnimationSystem clamps to final frame.
 *      → CorpseSystem spawns corpse + destroys entity.
 *
 * RESPONSIBILITIES
 * ----------------
 * Reads:
 *   • PlayerStateComponent
 *   • FacingComponent
 *   • SpriteComponent.animations (animationName → sheetName)
 *
 * Writes:
 *   • SpriteComponent.currentAnimation
 *   • Resets currentFrame + frameTimer when animation changes
 *
 * NOT RESPONSIBLE FOR:
 *   • Frame stepping (AnimationSystem)
 *   • Detecting animation completion (AnimationSystem)
 *   • Corpse spawning (CorpseSystem)
 *   • Destroying entities (CorpseSystem)
 *
 * ============================================================================
 */

#include "ECS/Systems/AnimationSelectionSystem.h"
#include "Engine/Rendering/Direction.h"

#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/FacingComponent.h"

namespace ECS
{
    // ------------------------------------------------------------------------
    // Convert diagonal → nearest horizontal (side‑scroller)
    // ------------------------------------------------------------------------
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

    // ------------------------------------------------------------------------
    // Apply animation + reset playback if changed
    // ------------------------------------------------------------------------
    static void ApplyAnimation(SpriteComponent& sprite,
                               const std::string& anim)
    {
        auto it = sprite.animations.find(anim);
        if (it == sprite.animations.end())
            return;

        if (sprite.currentAnimation != anim)
        {
            sprite.currentAnimation = anim;

            // Reset playback state (AnimationSystem will load sheet pointer)
            sprite.currentFrame = 0;
            sprite.frameTimer   = 0.0f;
        }
    }

    // ------------------------------------------------------------------------
    // Main System Update
    // ------------------------------------------------------------------------
    void AnimationSelectionSystem::Update(EntityRegistry& registry,
                                          ComponentManager& components,
                                          float dt)
    {
        components.ForEach<PlayerStateComponent>(
            [&](Entity e, PlayerStateComponent& state)
            {
                if (!components.Has<SpriteComponent>(e) ||
                    !components.Has<FacingComponent>(e))
                    return;

                auto& sprite = components.Get<SpriteComponent>(e);
                auto& facing = components.Get<FacingComponent>(e);

                // ------------------------------------------------------------
                // Determine horizontal animation suffix
                // ------------------------------------------------------------
                Game::Direction::Type animDir = ToHorizontal(facing.dir);
                const char* suffix = Game::Direction::ToAnimationSuffix(animDir);

                // ------------------------------------------------------------
                // Determine animation based on FSM state
                // ------------------------------------------------------------
                std::string anim;

                switch (state.state)
                {
                    case PlayerState::Idle:
                        anim = "idle_" + std::string(suffix);
                        break;

                    case PlayerState::Walk:
                        anim = "walk_" + std::string(suffix);
                        break;

                    case PlayerState::Run:
                        anim = "run_" + std::string(suffix);
                        break;

                    case PlayerState::Jump:
                        anim = "jump_up_" + std::string(suffix);
                        break;

                    case PlayerState::Fall:
                        anim = "running_jump_" + std::string(suffix);
                        break;

                    case PlayerState::Dash:
                        anim = "run_" + std::string(suffix);
                        break;

                    case PlayerState::Attack:
                        anim = "attack_" + std::string(suffix) + "_01";
                        break;

                    case PlayerState::Hurt:
                        anim = "hurt_" + std::string(suffix);
                        break;

                    case PlayerState::Dead:
                        anim = "death_" + std::string(suffix);
                        break;

                    case PlayerState::DeadFinished:
                        // AnimationSystem + CorpseSystem handle this state
                        return;

                    default:
                        anim = "idle_" + std::string(suffix);
                        break;
                }

                // ------------------------------------------------------------
                // Apply animation
                // ------------------------------------------------------------
                ApplyAnimation(sprite, anim);
            }
        );
    }
}