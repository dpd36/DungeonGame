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

#include "AnimationSelectionSystem.h"
#include "Engine/Rendering/Direction.h"

#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/PhysicsComponent.h"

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
        components.ForEach<SpriteComponent>(
            [&](Entity e, SpriteComponent& sprite)
            {
                if (!components.Has<FacingComponent>(e))
                    return;

                auto& facing = components.Get<FacingComponent>(e);

                const bool hasPlayerState = components.Has<PlayerStateComponent>(e);
                const bool hasAIState     = components.Has<AIStateComponent>(e);
                const bool hasPhysics     = components.Has<PhysicsComponent>(e);

                PhysicsComponent* phys = hasPhysics ? &components.Get<PhysicsComponent>(e) : nullptr;
                PlayerStateComponent* playerState =
                    hasPlayerState ? &components.Get<PlayerStateComponent>(e) : nullptr;
                AIStateComponent* aiState =
                    hasAIState ? &components.Get<AIStateComponent>(e) : nullptr;

                // ------------------------------------------------------------
                // Determine horizontal animation suffix
                // ------------------------------------------------------------
                Game::Direction::Type animDir = ToHorizontal(facing.dir);
                const char* suffix = Game::Direction::ToAnimationSuffix(animDir);

                // ------------------------------------------------------------
                // Monster / AI animation selection
                // ------------------------------------------------------------
                if (hasAIState)
                {
                    Game::Direction::Type dir = facing.dir;

                    // Collapse unsupported directions to east/west for now
                    if (dir == Game::Direction::North ||
                        dir == Game::Direction::South ||
                        dir == Game::Direction::NorthEast ||
                        dir == Game::Direction::SouthEast)
                    {
                        dir = Game::Direction::East;
                    }
                    else if (dir == Game::Direction::NorthWest ||
                            dir == Game::Direction::SouthWest)
                    {
                        dir = Game::Direction::West;
                    }

                    float speed = phys ? std::abs(phys->vx) : 0.0f;

                    // Hysteresis thresholds
                    constexpr float START_WALK = 20.0f;
                    constexpr float STOP_WALK  = 5.0f;

                    // Persist previous animation state
                    bool isCurrentlyWalking =
                        sprite.currentAnimation.find("walk") != std::string::npos;

                    bool moving;

                    if (isCurrentlyWalking)
                        moving = speed > STOP_WALK;
                    else
                        moving = speed > START_WALK;

                    if (moving)
                    {
                        if (dir == Game::Direction::East)
                            ApplyAnimation(sprite, "walk_east");
                        else
                            ApplyAnimation(sprite, "walk_west");
                    }
                    else
                    {
                        if (dir == Game::Direction::East)
                            ApplyAnimation(sprite, "idle_east");
                        else
                            ApplyAnimation(sprite, "idle_west");
                    }
                    

                    return;
                }

                // ------------------------------------------------------------
                // Player animation selection
                // ------------------------------------------------------------
                if (!playerState)
                    return;

                std::string anim;

                switch (playerState->state)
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