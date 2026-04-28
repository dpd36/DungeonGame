/**
 * ============================================================================
 * @file AnimationSystem.cpp
 * @brief Advances animation frames for all entities with a SpriteComponent.
 *
 * OVERVIEW
 * --------
 * AnimationSystem updates animation playback for all entities that have a
 * SpriteComponent. It resolves the correct SpriteSheet from the SpriteComponent's
 * animation map when animations change, advances frames based on
 * SpriteSheet::speed, and handles looping vs. one‑shot animations.
 *
 * DEATH PIPELINE
 * --------------
 * When a non‑looping "death_<dir>" animation finishes:
 *      PlayerState::Dead → PlayerState::DeadFinished
 * CorpseSystem will later spawn a corpse and destroy the entity.
 *
 * DEBUG
 * -----
 * • DebugOverlay.config.logging.animation gates animation logs
 * • DebugOverlay.config.logging.targetEntity filters logs
 * • DebugOverlay is updated AFTER animation logic
 *
 * ============================================================================
 */

#include "AnimationSystem.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"

#include "Engine/Rendering/SpriteSheetCache.h"
#include "Engine/DebugSystem/DebugOverlay.h"

namespace ECS
{
    template <typename F>
    struct ScopeExit { F f; ~ScopeExit() { f(); } };

    template <typename F>
    ScopeExit<F> MakeScopeExit(F f) { return {f}; }

    void AnimationSystem::Update(EntityRegistry& registry,
                                 ComponentManager& components,
                                 float dt)
    {
        components.ForEach<SpriteComponent>(
            [&](Entity e, SpriteComponent& sprite)
            {
                auto& overlay = Game::DebugOverlay::Get();
                const Game::DebugConfig& cfg = Game::DebugConfig::Get();

                const bool debugAnim   = cfg.logging.animation;
                const int  debugTarget = cfg.logging.targetEntity;

                // ---------------------------------------------------------------------
                // Debug guard (runs AFTER animation logic)
                // ---------------------------------------------------------------------
                auto debugGuard = MakeScopeExit([&]()
                {
                    if (debugAnim && e.id == debugTarget && sprite.sheet)
                    {
                        overlay.LogInfo(
                            "anim",
                            "e=" + std::to_string(e.id) +
                            " anim=" + sprite.currentAnimation +
                            " frame=" + std::to_string(sprite.currentFrame) +
                            " frameCount=" + std::to_string(sprite.sheet->frames.size()) +
                            " timer=" + std::to_string(sprite.frameTimer) +
                            " speed=" + std::to_string(sprite.sheet->speed) +
                            " loop=" + std::to_string(sprite.sheet->loop)
                        );
                    }

                    overlay.SetCurrentStateName(sprite.currentAnimation);
                    overlay.SetAnimationFrame(sprite.currentFrame);
                    overlay.SetAnimationFrameTimer(sprite.frameTimer);
                });

                // ---------------------------------------------------------------------
                // Resolve animation → SpriteSheet
                // ---------------------------------------------------------------------
                auto it = sprite.animations.find(sprite.currentAnimation);
                if (it == sprite.animations.end())
                {
                    if (sprite.animations.empty())
                    {
                        sprite.sheet = nullptr;
                        return;
                    }

                    auto fallback = sprite.animations.find("idle_south");
                    if (fallback == sprite.animations.end())
                        fallback = sprite.animations.begin();

                    sprite.currentAnimation = fallback->first;
                    it = fallback;
                }

                Game::SpriteSheet& sheetRef = it->second;

                // ---------------------------------------------------------------------
                // Resolve active sheet every tick.
                // SpriteComponent can be moved inside component storage, which can
                // invalidate pointers into its internal animation map.
                // ---------------------------------------------------------------------
                sprite.sheet = &sheetRef;

                if (sprite.currentAnimation != sprite.lastAnimation)
                {
                    sprite.currentFrame  = 0;
                    sprite.frameTimer    = 0.0f;
                    sprite.lastAnimation = sprite.currentAnimation;
                }

                const Game::SpriteSheet* sheet = sprite.sheet;
                if (!sheet || sheet->frames.empty())
                    return;

                // ---------------------------------------------------------------------
                // STATIC / NON‑ANIMATED SHEETS
                // ---------------------------------------------------------------------
                if (sheet->frames.size() <= 1 || sheet->speed <= 0.0f)
                {
                    sprite.currentFrame = 0;
                    sprite.frameTimer   = 0.0f;
                    return;
                }

                // ---------------------------------------------------------------------
                // NORMAL ANIMATION
                // ---------------------------------------------------------------------
                sprite.frameTimer += dt;

                if (sprite.frameTimer < sheet->speed)
                    return;

                sprite.frameTimer -= sheet->speed;
                sprite.currentFrame++;

                const int frameCount = static_cast<int>(sheet->frames.size());

                if (sheet->loop)
                {
                    if (sprite.currentFrame >= frameCount)
                        sprite.currentFrame = 0;
                    return;
                }

                if (sprite.currentFrame >= frameCount)
                {
                    sprite.currentFrame = frameCount - 1; // clamp
                
                    if (components.Has<PlayerStateComponent>(e))
                    {
                        auto& state = components.Get<PlayerStateComponent>(e);
                
                        // -------------------------------------------------------------
                        // DEATH ANIMATION COMPLETION
                        // -------------------------------------------------------------
                        if (state.state == PlayerState::Dead)
                        {
                            state.previousState = state.state;
                            state.state         = PlayerState::DeadFinished;
                            state.stateTimer    = 0.0f;
                            return;
                        }

                        // -------------------------------------------------------------
                        // KNOCKBACK ANIMATION COMPLETION
                        // -------------------------------------------------------------
                        if (state.state == PlayerState::Knockback)
                        {
                            state.previousState = state.state;
                            state.state = PlayerState::Idle;
                            state.stateTimer = 0.0f;
                            return;
                        }
                
                        // -------------------------------------------------------------
                        // ATTACK ANIMATION COMPLETION
                        // -------------------------------------------------------------
                        if (state.state == PlayerState::Attack)
                        {
                            state.previousState = state.state;
                
                            bool grounded = false;
                            float vx = 0.0f;
                
                            if (components.Has<PhysicsComponent>(e))
                            {
                                const auto& phys = components.Get<PhysicsComponent>(e);
                                grounded = phys.isGrounded;
                                vx = phys.vx;
                            }
                
                            if (!grounded)
                                state.state = PlayerState::Fall;
                            else if (std::abs(vx) > 0.1f)
                                state.state = PlayerState::Run;
                            else
                                state.state = PlayerState::Idle;
                
                            state.stateTimer = 0.0f;
                            return;
                        }
                    }

                    if (components.Has<AIStateComponent>(e))
                    {
                        auto& ai = components.Get<AIStateComponent>(e);

                        if (ai.state == AIState::Attack)
                        {
                            if (components.Has<HitboxComponent>(e))
                            {
                                auto& hitbox = components.Get<HitboxComponent>(e);
                                hitbox.active = false;
                            }

                            if (components.Has<CombatStatsComponent>(e))
                            {
                                auto& combat = components.Get<CombatStatsComponent>(e);
                                combat.attackTimer = combat.attackCooldown;
                            }

                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                            return;
                        }

                        if (ai.state == AIState::RangedAttack)
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                            return;
                        }
                    }
                }
            }
        );
    }
}
