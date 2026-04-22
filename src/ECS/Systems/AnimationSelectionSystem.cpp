/**
 * ============================================================================
 * @file AnimationSelectionSystem.cpp
 * @brief Selects the correct animation for an entity based on FSM state
 *        and facing direction. This system chooses *which* animation to play.
 * ============================================================================
 */

 #include <initializer_list>

#include "AnimationSelectionSystem.h"
#include "Engine/Rendering/Direction.h"

#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"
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

    static void ApplyFirstAvailable(SpriteComponent& sprite,
                                    std::initializer_list<std::string> anims)
    {
        for (const auto& anim : anims)
        {
            auto it = sprite.animations.find(anim);
            if (it != sprite.animations.end())
            {
                ApplyAnimation(sprite, anim);
                return;
            }
        }
    }

    static void ApplyAILocomotionAnimation(SpriteComponent& sprite,
                                           Game::Direction::Type dir,
                                           float speed)
    {
        const std::string dirSuffix = Game::Direction::ToAnimationSuffix(dir);

        constexpr float START_RUN  = 20.0f;
        constexpr float STOP_RUN   = 8.0f;
        constexpr float START_WALK = 5.0f;
        constexpr float STOP_WALK  = 2.0f;

        const bool isCurrentlyRunning =
            sprite.currentAnimation.find("run_") != std::string::npos;

        const bool isCurrentlyWalking =
            sprite.currentAnimation.find("walk_") != std::string::npos;

        const bool running = isCurrentlyRunning
        ? (speed > STOP_RUN)
        : (speed > START_RUN);

        const bool walking = isCurrentlyWalking
        ? (speed > STOP_WALK)
        : (speed > START_WALK);

        if (running)
        {
            ApplyFirstAvailable(sprite, {
            "run_" + dirSuffix,
            "walk_" + dirSuffix
            });
            return;
        }

        if (walking)
        {
            ApplyFirstAvailable(sprite, {
            "walk_" + dirSuffix
            });
            return;
        }

        ApplyFirstAvailable(sprite, {
        "idle_" + dirSuffix
        });
    }

    static void ApplyAIPatrolAnimation(SpriteComponent& sprite,
                                       Game::Direction::Type dir,
                                       float speed)
    {
        const std::string dirSuffix = Game::Direction::ToAnimationSuffix(dir);

        constexpr float START_WALK = 5.0f;
        constexpr float STOP_WALK  = 2.0f;

        const bool isCurrentlyWalking =
        sprite.currentAnimation.find("walk_") != std::string::npos;

        const bool walking = isCurrentlyWalking
        ? (speed > STOP_WALK)
        : (speed > START_WALK);

        if (walking)
        {
            ApplyFirstAvailable(sprite, {
            "walk_" + dirSuffix
            });
            return;
        }

        ApplyFirstAvailable(sprite, {
        "idle_" + dirSuffix
        });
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
                    const std::string dirSuffix = Game::Direction::ToAnimationSuffix(dir);

                    // ------------------------------------------------------------
                    // GLOBAL ENEMY DEATH / KNOCKBACK OVERRIDES
                    // ------------------------------------------------------------
                    if (components.Has<HealthComponent>(e))
                    {
                        const auto& health = components.Get<HealthComponent>(e);
                        if (!health.alive)
                        {
                            ApplyFirstAvailable(sprite, {
                                "death_" + dirSuffix
                            });
                            return;
                        }
                    }

                    const bool knockbackAnimInProgress =
                        (sprite.currentAnimation == "knockback_" + dirSuffix ||
                         sprite.currentAnimation == "hit_" + dirSuffix) &&
                        sprite.sheet &&
                        !sprite.sheet->loop &&
                        sprite.currentFrame < static_cast<int>(sprite.sheet->frames.size()) - 1;

                    if (knockbackAnimInProgress)
                    {
                        return;
                    }

                    if (components.Has<CombatStatsComponent>(e))
                    {
                        const auto& combat = components.Get<CombatStatsComponent>(e);

                        bool delaySkeletonKnockbackAnim = false;

                        if (components.Has<EnemyTag>(e))
                        {
                            const auto& tag = components.Get<EnemyTag>(e);
                            if (tag.baseType == "Skeleton")
                            {
                                // Let the initial physical shove read first,
                                // then begin the authored knockback animation.
                                delaySkeletonKnockbackAnim = combat.hurtCooldown > 0.10f;
                            }
                        }

                        if (combat.hurtCooldown > 0.0f && !delaySkeletonKnockbackAnim)
                        {
                            ApplyFirstAvailable(sprite, {
                                "knockback_" + dirSuffix,
                                "hit_" + dirSuffix
                            });
                            return;
                        }
                    }

                    // ------------------------------------------------------------
                    // GLOBAL ENEMY DEATH / KNOCKBACK OVERRIDES
                    // ------------------------------------------------------------
                    if (components.Has<HealthComponent>(e))
                    {
                        const auto& health = components.Get<HealthComponent>(e);
                        if (!health.alive)
                        {
                            ApplyFirstAvailable(sprite, {
                                "death_" + dirSuffix
                            });
                            return;
                        }
                    }

                    const bool knockbackAnimInProgress =
                        (sprite.currentAnimation == "knockback_" + dirSuffix ||
                         sprite.currentAnimation == "hit_" + dirSuffix) &&
                        sprite.sheet &&
                        !sprite.sheet->loop &&
                        sprite.currentFrame < static_cast<int>(sprite.sheet->frames.size()) - 1;

                    if (knockbackAnimInProgress)
                    {
                        return;
                    }

                    if (components.Has<CombatStatsComponent>(e))
                    {
                        const auto& combat = components.Get<CombatStatsComponent>(e);

                        bool delaySkeletonKnockbackAnim = false;

                        if (components.Has<EnemyTag>(e))
                        {
                            const auto& tag = components.Get<EnemyTag>(e);
                            if (tag.baseType == "Skeleton")
                            {
                                // Let the initial physical shove read first,
                                // then begin the authored knockback animation.
                                delaySkeletonKnockbackAnim = combat.hurtCooldown > 0.10f;
                            }

                        if (combat.hurtCooldown > 0.0f && !delaySkeletonKnockbackAnim)
                        {
                            ApplyFirstAvailable(sprite, {
                                "knockback_" + dirSuffix,
                                "hit_" + dirSuffix
                            });
                            return;
                        }
                    }

                    // ------------------------------------------------------------
                    // DETERMINISTIC AI STATE -> ANIMATION MAPPING
                    // ------------------------------------------------------------
                    const float speed = phys ? std::abs(phys->vx) : 0.0f;

                    switch (aiState.state)
                    {
                        case AIState::Idle:
                            ApplyAIPatrolAnimation(sprite, dir, speed);
                            return;

                        case AIState::Patrol:
                            ApplyAIPatrolAnimation(sprite, dir, speed);
                            return;

                        case AIState::Alerted:
                        case AIState::Chase:
                        case AIState::Flee:
                            ApplyAILocomotionAnimation(sprite, dir, speed);
                            return;

                        case AIState::Attack:
                            ApplyFirstAvailable(sprite, {
                                "attack_" + dirSuffix + "_01",
                                "attack_" + dirSuffix
                            });
                            return;

                        case AIState::RangedAttack:
                            ApplyFirstAvailable(sprite, {
                                "shoot_" + dirSuffix,
                                "ranged_attack_" + dirSuffix,
                                "attack_" + dirSuffix + "_01",
                                "idle_" + dirSuffix
                            });
                            return;

                        case AIState::Block:
                        {
                            if (components.Has<AIBlockComponent>(e))
                            {
                                auto& block = components.Get<AIBlockComponent>(e);

                                if (block.inWindup || block.justStartedBlock)
                                {
                                    ApplyFirstAvailable(sprite, {
                                        "block_" + dirSuffix,
                                        "idle_block_" + dirSuffix
                                    });
                                    return;
                                }
                            }

                            ApplyFirstAvailable(sprite, {
                                "idle_block_" + dirSuffix,
                                "block_" + dirSuffix
                            });
                            return;
                        }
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