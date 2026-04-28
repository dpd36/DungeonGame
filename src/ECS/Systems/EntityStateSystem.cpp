/**
 * ============================================================================
 * @file EntityStateSystem.cpp
 * @brief Gameplay finite-state machine for controllable entities (Player).
 *
 * RESPONSIBILITIES
 * ----------------
 * • Select gameplay state (Idle, Walk, Run, Jump, Fall, Attack, Dash, Hurt)
 * • Manage timers: stateTimer, coyote, jump buffer, cooldowns, invuln
 * • Apply dash impulse (PhysicsComponent)
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Physics integration (PhysicsMovementSystem)
 * • Collision resolution (CollisionSystem)
 * • Animation selection (AnimationSelectionSystem)
 * • Animation frame stepping (AnimationSystem)
 *
 * DEBUG
 * -----
 * • Uses DebugOverlay::IsEnabled("fsm")
 * • Uses DebugOverlay::LogInfo("fsm", ...)
 * ============================================================================
 */

#include "EntityStateSystem.h"

// Components
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/InputComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "ECS/Components/SoundComponent.h"

#include "Engine/Rendering/Direction.h"
#include "Engine/DebugSystem/DebugOverlay.h"

// -----------------------------------------------------------------------------
// Scope-exit helper
// -----------------------------------------------------------------------------
template <typename F>
struct ScopeExit { F f; ~ScopeExit() { f(); } };
template <typename F>
ScopeExit<F> MakeScopeExit(F f) { return {f}; }

namespace ECS
{
    void EntityStateSystem::Update(EntityRegistry& registry,
                                   ComponentManager& components,
                                   float dt)
    {
        constexpr float HURT_DURATION = 0.35f;

        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag&)
            {
                // ---------------------------------------------------------------------
                // Required components
                // ---------------------------------------------------------------------
                if (!components.Has<PlayerStateComponent>(e) ||
                    !components.Has<PhysicsComponent>(e) ||
                    !components.Has<SpriteComponent>(e) ||
                    !components.Has<FacingComponent>(e) ||
                    !components.Has<MovementStatsComponent>(e))
                {
                    return;
                }

                auto& state  = components.Get<PlayerStateComponent>(e);
                auto& phys   = components.Get<PhysicsComponent>(e);
                auto& sprite = components.Get<SpriteComponent>(e);
                auto& face   = components.Get<FacingComponent>(e);
                auto& move   = components.Get<MovementStatsComponent>(e);

                InputComponent* input =
                    components.Has<InputComponent>(e)
                    ? &components.Get<InputComponent>(e)
                    : nullptr;

                if (state.state == PlayerState::Dead ||
                    state.state == PlayerState::DeadFinished)
                {
                    return;
                }

                // ---------------------------------------------------------------------
                // Debug guard
                // ---------------------------------------------------------------------
                bool debugFSM = Game::DebugOverlay::Get().GetConfig().logging.fsm;
                auto debugGuard = MakeScopeExit([&]()
                {
                    if (debugFSM)
                    {
                        Game::DebugOverlay::Get().LogInfo(
                            "fsm",
                            "e=" + std::to_string(e.id) +
                            " state=" + std::to_string((int)state.state) +
                            " timer=" + std::to_string(state.stateTimer) +
                            " atkCD=" + std::to_string(state.attackCooldown) +
                            " dashCD=" + std::to_string(state.dashCooldown) +
                            " grounded=" + std::to_string(phys.isGrounded) +
                            " vx=" + std::to_string(phys.vx) +
                            " vy=" + std::to_string(phys.vy) +
                            " anim=" + sprite.currentAnimation
                        );
                    }
                });

                // ---------------------------------------------------------------------
                // Timers
                // ---------------------------------------------------------------------
                state.stateTimer += dt;

                state.coyoteTimer = phys.isGrounded
                    ? 0.0f
                    : state.coyoteTimer + dt;

                if (input && input->jumpPressed)
                    state.jumpBufferTimer = 0.0f;
                else
                    state.jumpBufferTimer += dt;

                state.dashCooldown   = std::max(0.0f, state.dashCooldown   - dt);
                state.attackCooldown = std::max(0.0f, state.attackCooldown - dt);
                state.invulnTimer    = std::max(0.0f, state.invulnTimer    - dt);

                // =========================================================================
                // HURT
                // =========================================================================
                if (state.state == PlayerState::Hurt)
                {
                    state.jumpBufferTimer = move.jumpBufferTime;
                    state.dashTimer = 0.0f;

                    if (state.attackCooldown < 0.15f)
                        state.attackCooldown = 0.15f;

                    if (state.stateTimer >= HURT_DURATION)
                    {
                        if (!phys.isGrounded)
                            state.state = PlayerState::Fall;
                        else if (std::abs(phys.vx) > 0.1f)
                            state.state = PlayerState::Run;
                        else
                            state.state = PlayerState::Idle;

                        state.stateTimer = 0.0f;
                    }
                    return;
                }

                // =========================================================================
                // DASH
                // =========================================================================
                if (state.state == PlayerState::Dash)
                {
                    state.dashTimer -= dt;

                    if (state.dashTimer <= 0.0f)
                    {
                        if (!phys.isGrounded)
                            state.state = PlayerState::Fall;
                        else if (std::abs(phys.vx) > 0.1f)
                            state.state = PlayerState::Run;
                        else
                            state.state = PlayerState::Idle;

                        state.stateTimer = 0.0f;
                    }
                    return;
                }

                // =========================================================================
                // ATTACK INPUT
                // =========================================================================
                if (input && input->attackPressed && state.attackCooldown <= 0.0f)
                {
                    state.previousState  = state.state;
                    state.state          = PlayerState::Attack;
                    state.attackCooldown = 0.35f;
                    state.stateTimer     = 0.0f;

                    if (debugFSM)
                        Game::DebugOverlay::Get().LogInfo("fsm", "ENTER ATTACK: e=" + std::to_string(e.id));

                    return;
                }

                // =========================================================================
                // DASH INPUT
                // =========================================================================
                if (input && input->dashPressed && state.dashCooldown <= 0.0f)
                {
                    state.previousState = state.state;
                    state.state         = PlayerState::Dash;

                    state.dashCooldown = 0.75f;
                    state.dashTimer    = move.dashDuration;
                    state.stateTimer   = 0.0f;

                    float dx = 0.0f;
                    float dy = 0.0f;

                    if (input && std::abs(input->moveX) > 0.1f)
                        dx = (input->moveX > 0.0f) ? 1.0f : -1.0f;
                    else
                        Game::Direction::ToVector(face.dir, dx, dy);

                    phys.vx = dx * move.dashSpeed;
                    phys.vy = dy * move.dashSpeed;

                    return;
                }

                // =========================================================================
                // ATTACK ACTIVE
                // =========================================================================
                if (state.state == PlayerState::Attack)
                {
                    return;
                }

                // =========================================================================
                // AIR STATES
                // =========================================================================
                if (!phys.isGrounded)
                {
                    state.previousState = state.state;
                    state.state = (phys.vy < 0.0f)
                        ? PlayerState::Jump
                        : PlayerState::Fall;
                }

                // =========================================================================
                // VARIABLE JUMP HEIGHT (short hop)
                // =========================================================================
                if (input &&
                    state.state == PlayerState::Jump &&
                    !input->jumpHeld &&
                    phys.vy < 0.0f &&
                    !state.jumpCutApplied)
                {
                    phys.vy *= 0.5f;
                    state.jumpCutApplied = true;
                }

                // =========================================================================
                // JUMP (buffered + coyote)
                // =========================================================================
                bool canJump =
                    state.jumpBufferTimer < move.jumpBufferTime &&
                    (phys.isGrounded || state.coyoteTimer < move.coyoteTime);

                if (canJump)
                {
                    state.previousState   = state.state;
                    state.state           = PlayerState::Jump;
                    state.stateTimer      = 0.0f;
                    state.jumpCutApplied  = false;

                    phys.vy = -move.jumpImpulse;
                    state.jumpBufferTimer = move.jumpBufferTime;
                    return;
                }

                // =========================================================================
                // WALK / RUN / IDLE
                // =========================================================================
                float speed = std::abs(phys.vx);

                const float walkThreshold = 1.0f;
                const float runThreshold  = move.walkSpeed;

                state.previousState = state.state;

                if (speed > runThreshold)
                    state.state = PlayerState::Run;
                else if (speed > walkThreshold)
                    state.state = PlayerState::Walk;
                else
                    state.state = PlayerState::Idle;

                // =========================================================================
                // FOOTSTEP REQUEST
                // =========================================================================
                if (components.Has<SoundComponent>(e))
                {
                    auto& sound = components.Get<SoundComponent>(e);

                    if (sound.footstepTimer > 0.0f)
                        sound.footstepTimer -= dt;

                    const bool stepping = phys.isGrounded &&
                                          (state.state == PlayerState::Walk ||
                                           state.state == PlayerState::Run);

                    if (stepping && sound.footstepTimer <= 0.0f)
                    {
                        sound.requestFootstep = true;
                        sound.footstepTimer   = sound.footstepInterval;
                    }
                    else if (!stepping)
                    {
                        sound.footstepTimer = 0.0f;
                    }
                }
            }
        );
    }
}