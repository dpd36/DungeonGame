#pragma once

/**
 * ============================================================================
 * @file BackdropDefinition.h
 * @brief Data-only runtime definitions for layered backdrop stacks.
 *
 * OVERVIEW
 * --------
 * A backdrop stack is a reusable, numeric-ID visual background definition.
 * Each stack contains one or more ordered layers rendered back-to-front.
 *
 * Each layer defines:
 *   • textureId resolved through TextureManager
 *   • render mode
 *   • parallax values
 *   • optional overscan for cover-style rendering
 *
 * This file performs no rendering, no file I/O, and owns no textures.
 * ============================================================================
 */

#include <string>
#include <vector>

namespace Game
{
    enum class BackdropRenderMode
    {
        Cover,
        TileX,
        TileXY
    };

    struct BackdropLayerDefinition
    {
        std::string textureId;      ///< Runtime TextureManager ID
        std::string texturePath;    ///< Project-relative source path for loader/debug

        BackdropRenderMode mode = BackdropRenderMode::Cover;

        float parallaxX = 0.0f;
        float parallaxY = 0.0f;

        // Used by Cover mode only. 1.0 = exact cover, >1.0 = extra bleed.
        float overscan = 1.0f;
    };

    struct BackdropStackDefinition
    {
        int id = 0;

        std::string name;
        std::string description;

        // Ordered back-to-front.
        std::vector<BackdropLayerDefinition> layers;
    };
}