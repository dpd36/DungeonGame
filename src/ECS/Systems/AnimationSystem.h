#pragma once

#include "ECS/System.h"

/**
 * ============================================================================
 * @file AnimationSystem.h
 * @brief Advances sprite animations based on delta time.
 *
 * OVERVIEW
 * --------
 * AnimationSystem is responsible for advancing animation frames for all
 * entities with a SpriteComponent. It does NOT choose which animation to play;
 * AnimationSelectionSystem is the sole authority for selecting animation keys.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Load the correct SpriteSheet when currentAnimation changes
 * • Advance frames based on SpriteSheet.speed
 * • Handle looping vs. one‑shot animations
 * • Clamp non‑looping animations on their final frame
 * • Detect completion of death animations and transition:
 *        PlayerState::Dead → PlayerState::DeadFinished
 *
 * READS
 * -----
 * • SpriteComponent (currentAnimation, sheet, currentFrame, frameTimer)
 * • PlayerStateComponent (for death‑animation completion)
 *
 * WRITES
 * ------
 * • SpriteComponent.currentFrame
 * • SpriteComponent.frameTimer
 * • SpriteComponent.sheet (when animation changes)
 * • PlayerStateComponent.state (Dead → DeadFinished)
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Choosing animations (AnimationSelectionSystem)
 * • Rendering (RendererSystem)
 * • Corpse spawning (CorpseSystem)
 *
 * DEBUG INTEGRATION
 * -----------------
 * • DebugOverlay is updated AFTER animation logic
 * • DebugOverlay.config.logging.animation controls animation debug output
 * • DebugOverlay.config.logging.targetEntity filters debug output
 *
 * ============================================================================
 */

namespace ECS
{
    class AnimationSystem : public System
    {
    public:
        AnimationSystem() : System(SystemPhase::Logic) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        // Animation does not use fixed-step updates
        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}
    };
}