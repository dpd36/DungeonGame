#pragma once

#include "ECS/ComponentNamespaceGuard.h"

#include <string>
#include <unordered_map>

#include "Engine/Rendering/SpriteID.h"
#include "Engine/Rendering/SpriteSheet.h"

namespace ECS
{
    /**
     * SpriteComponent
     * ---------------
     * Stores animation state for an entity.
     *
     * NEW ARCHITECTURE (Post‑Refactor)
     * --------------------------------
     * • SpriteSheets are NOT stored per‑entity anymore.
     * • SystemLoader + SpriteDataLoader load all SpriteSheets globally.
     * • SpriteSheetCache owns all SpriteSheet objects.
     * • SpriteComponent stores:
     *      - animationName → sheetName (string → string)
     *      - pointer to the active SpriteSheet
     *      - current animation state (frame, timer, etc.)
     *
     * Responsibilities:
     *   - Identify which sprite set to use (SpriteID)
     *   - Map animation names to sheet names
     *   - Track current animation name
     *   - Track active SpriteSheet pointer
     *   - Track frame index + timer
     *   - Provide pivot, scale, rotation, feet offset
     *
     * NOT RESPONSIBLE FOR:
     *   - Loading SpriteSheets (SystemLoader)
     *   - Animation stepping (AnimationSystem)
     *   - Rendering (RenderSystem)
     */
    struct SpriteComponent
    {
        // Identifies which sprite set to load (player, slime, item, etc.)
        Game::SpriteID sprite = Game::SpriteID::None;

        // Map of animationName → sheetName (populated by SystemLoader)
        std::unordered_map<std::string, Game::SpriteSheet> animations;

        // Pointer to the active SpriteSheet (from SpriteSheetCache)
        const Game::SpriteSheet* sheet = nullptr;

        // Name of the currently active animation (e.g., "run_east")
        std::string currentAnimation = "idle_south";

        // Name of the last played animation (used for transitions)
        std::string lastAnimation;

        std::string layerName = "entities";

        // Current frame index within the active animation
        int currentFrame = 0;

        // Accumulated time used to advance frames
        float frameTimer = 0.0f;

        // NEW: Pivot point (0–1 range)
        // (0,0) = top-left, (0.5,1) = center-bottom (recommended)
        float pivotX = 0.5f;
        float pivotY = 1.0f;

        // Visual scaling (NOT in TransformComponent)
        float scaleX = 1.0f;
        float scaleY = 1.0f;

        // Feet offset (pixels from bottom of frame to feet)
        float feetOffsetFromBottom = 0.0f;
        
        // Rotation in degrees (visual only)
        float rotation = 0.0f;
    };
}

ECS_REQUIRE_NAMESPACE(SpriteComponent);
