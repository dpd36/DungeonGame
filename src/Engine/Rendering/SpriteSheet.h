#pragma once

#include <vector>
#include <SDL2/SDL.h>

/**
 * SpriteSheet
 * -----------
 * Represents a single animation sequence loaded from SpriteData JSON.
 *
 * A SpriteSheet contains:
 *   - A texture (SDL_Texture*) loaded by TextureManager
 *   - Frame width/height for slicing the sheet
 *   - A list of frame indices (0..N)
 *   - Animation speed (seconds per frame)
 *   - Loop flag (true = wrap, false = clamp on last frame)
 *
 * This struct is populated by SpriteDataLoader and consumed by:
 *   - AnimationSystem (frame stepping, looping, turn animation)
 *   - RendererSystem (drawing the correct frame)
 *
 * Notes:
 *   - This is intentionally a POD-style struct with no logic.
 *     All behavior lives in AnimationSystem and RendererSystem.
 *   - SpriteComponent holds the active SpriteSheet for the current animation.
 */

namespace Game
{
    struct SpriteSheet
    {
        // The texture containing all frames for this animation
        SDL_Texture* texture = nullptr;

        // Width and height of each frame in the sheet
        int frameWidth = 0;
        int frameHeight = 0;

        // Seconds per frame (e.g., 0.10 = 10 FPS)
        float speed = 0.0f;

        // Ordered list of frame indices (0..N)
        std::vector<int> frames;

        // Whether the animation loops (true) or stops on the last frame (false)
        bool loop = true;
    };
} // namespace Game

