#pragma once

/**
 * ============================================================================
 * @file AnimationSelectionSystem.h
 * @brief Selects the correct animation for an entity based on FSM state
 *        and facing direction. This system chooses *which* animation to play,
 *        while AnimationSystem is responsible for advancing frames.
 *
 * CHANGE LOG (SCRUM‑164 → SCRUM‑DeathPipeline):
 *  - Migrated animation selection out of EntityStateSystem.
 *  - Added support for 8‑direction facing (NE, NW, SE, SW).
 *  - Added diagonal → horizontal fallback for side‑scroller.
 *  - Integrated turn animation override (turnTimer).
 *  - Removed legacy writes to SpriteSheet metadata.
 *  - Added support for PlayerState::Dead.
 *  - PlayerState::DeadFinished is now handled by AnimationSystem + CorpseSystem.
 *
 * RESPONSIBILITIES:
 *   - Reads:
 *        • PlayerStateComponent
 *        • FacingComponent
 *        • SpriteComponent.animations (animationName → sheetName)
 *
 *   - Writes:
 *        • SpriteComponent.currentAnimation
 *        • Resets currentFrame + frameTimer when animation changes
 *
 * NOTES:
 *   - This system does NOT advance frames (AnimationSystem handles that).
 *   - This system does NOT modify gameplay state (FSM handles that).
 *   - SpriteComponent.sheet is resolved by AnimationSystem.
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/PlayerStateComponent.h"

namespace ECS
{
    class AnimationSelectionSystem : public System
    {
    public:
        AnimationSelectionSystem()
            : ECS::System(ECS::SystemPhase::Logic) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}
    };
}