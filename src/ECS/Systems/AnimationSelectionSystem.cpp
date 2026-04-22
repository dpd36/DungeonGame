/**
 * ============================================================================
 * @file AnimationSelectionSystem.cpp
 * @brief Selects the correct animation for an entity based on FSM state
 *        and facing direction. This system chooses *which* animation to play.
 * ============================================================================
 */

#include "AnimationSelectionSystem.h"
#include "Engine/Rendering/Direction.h"

#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/CombatStatsComponent.h"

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

    static void ApplyAnimation(SpriteComponent& sprite,
                               const std::string& anim)
    {
        auto it = sprite.animations.find(anim);
        if (it == sprite.animations.end())
            return;

        if (sprite.currentAnimation != anim)
        {
            sprite.currentAnimation = anim;
            sprite.currentFrame = 0;
            sprite.frameTimer = 0.0f;
        }
    }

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

                const bool isPlayer       = components.Has<PlayerTag>(e);
                const bool hasPlayerState = components.Has<PlayerStateComponent>(e);
                const bool hasAIState     = components.Has<AIStateComponent>(e);
                const bool hasPhysics     = components.Has<PhysicsComponent>(e);

                PhysicsComponent* phys =
                    hasPhysics ? &components.Get<PhysicsComponent>(e) : nullptr;

                PlayerStateComponent* playerState =
                    hasPlayerState ? &components.Get<PlayerStateComponent>(e) : nullptr;

                Game::Direction::Type animDir = ToHorizontal(facing.dir);
                const char* suffix = Game::Direction::ToAnimationSuffix(animDir);

                // --------------------------------------------------------------------
                // GLOBAL DEATH OVERRIDE
                // Applies to player + enemies + any entity with PlayerStateComponent
                // --------------------------------------------------------------------
                if (playerState && isPlayer)
                {
                    if (playerState->state == PlayerState::Dead)
                    {
                        Game::Direction::Type deathDir = ToHorizontal(playerState->deathFacing);
                        const char* deathSuffix = Game::Direction::ToAnimationSuffix(deathDir);
                        ApplyAnimation(sprite, "death_" + std::string(deathSuffix));
                        return;
                    }

                    if (playerState->state == PlayerState::DeadFinished)
                    {
                        return;
                    }

                    if (playerState->state == PlayerState::Knockback)
                    {
                        Game::Direction::Type knockDir = ToHorizontal(facing.dir);

                        if (knockDir == Game::Direction::East)
                            ApplyAnimation(sprite, "knockback_east");
                        else
                            ApplyAnimation(sprite, "knockback_west");

                        return;
                    }
                }

                // --------------------------------------------------------------------
                // Monster / AI animation selection
                // --------------------------------------------------------------------
                if (hasAIState)
                {
                    auto& aiState = components.Get<AIStateComponent>(e);
                
                    Game::Direction::Type dir = ToHorizontal(facing.dir);
                    float speed = phys ? std::abs(phys->vx) : 0.0f;

                    if (components.Has<HealthComponent>(e))
                    {
                        const auto& health = components.Get<HealthComponent>(e);
                        if (!health.alive)
                        {
                            if (dir == Game::Direction::East)
                                ApplyAnimation(sprite, "death_east");
                            else
                                ApplyAnimation(sprite, "death_west");

                            return;
                        }
                    }

                    if (components.Has<CombatStatsComponent>(e))
                    {
                        const auto& combat = components.Get<CombatStatsComponent>(e);
                        if (combat.hurtCooldown > 0.0f)
                        {
                            if (dir == Game::Direction::East)
                                ApplyAnimation(sprite, "knockback_east");
                            else
                                ApplyAnimation(sprite, "knockback_west");

                            return;
                        }
                    }

                    // ------------------------------------------------------------
                    // AI BLOCK ANIMATION
                    // ------------------------------------------------------------
                    if (aiState.state == AIState::Block)
                    {
                        if (components.Has<AIBlockComponent>(e))
                        {
                            auto& block = components.Get<AIBlockComponent>(e);

                            // Wind-up / shield raise cue
                            if (block.inWindup || block.justStartedBlock)
                            {
                                if (dir == Game::Direction::East)
                                {
                                    if (sprite.animations.count("block_east"))
                                        ApplyAnimation(sprite, "block_east");
                                    else
                                        ApplyAnimation(sprite, "idle_block_east");
                                }
                                else
                                {
                                    if (sprite.animations.count("block_west"))
                                        ApplyAnimation(sprite, "block_west");
                                    else
                                        ApplyAnimation(sprite, "idle_block_west");
                                }

                                return;
                            }

                            // Active hold + recovery use idle block hold pose
                            if (dir == Game::Direction::East)
                                ApplyAnimation(sprite, "idle_block_east");
                            else
                                ApplyAnimation(sprite, "idle_block_west");

                            return;
                        }

                        if (dir == Game::Direction::East)
                            ApplyAnimation(sprite, "idle_block_east");
                        else
                            ApplyAnimation(sprite, "idle_block_west");

                        return;
                    }
                
                    // ------------------------------------------------------------
                    // AI ATTACK ANIMATION
                    // ------------------------------------------------------------
                    if (aiState.state == AIState::Attack)
                    {
                        if (dir == Game::Direction::East)
                            ApplyAnimation(sprite, "attack_east_01");
                        else
                            ApplyAnimation(sprite, "attack_west_01");
                
                        return;
                    }

                    // ------------------------------------------------------------
                    // AI RANGED ATTACK ANIMATION
                    // ------------------------------------------------------------
                    if (aiState.state == AIState::RangedAttack)
                    {
                        if (dir == Game::Direction::East)
                        {
                            if (sprite.animations.count("ranged_attack_east"))
                                ApplyAnimation(sprite, "ranged_attack_east");
                            else
                                ApplyAnimation(sprite, "idle_east");
                        }
                        else
                        {
                            if (sprite.animations.count("ranged_attack_west"))
                                ApplyAnimation(sprite, "ranged_attack_west");
                            else
                                ApplyAnimation(sprite, "idle_west");
                        }

                        return;
                    }
                
                    // ------------------------------------------------------------
                    // AI MOVEMENT / IDLE
                    // ------------------------------------------------------------
                    constexpr float START_WALK = 20.0f;
                    constexpr float STOP_WALK  = 5.0f;
                
                    bool isCurrentlyWalking =
                        sprite.currentAnimation.find("walk") != std::string::npos;
                
                    bool moving = isCurrentlyWalking
                        ? (speed > STOP_WALK)
                        : (speed > START_WALK);
                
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

                // --------------------------------------------------------------------
                // Player animation selection
                // --------------------------------------------------------------------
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
                        return;

                    default:
                        anim = "idle_" + std::string(suffix);
                        break;
                }

                ApplyAnimation(sprite, anim);
            }
        );
    }
}