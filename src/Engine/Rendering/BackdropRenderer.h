#pragma once

/**
 * ============================================================================
 * @file BackdropRenderer.h
 * @brief Dedicated renderer for scalable/tiled backdrops.
 *
 * OVERVIEW
 * --------
 * BackdropRenderer renders backdrop definitions before tile layers.
 * It supports:
 *   • numeric backdrop IDs
 *   • per-backdrop parallax
 *   • scaled rendering
 *   • tiled rendering
 *
 * BackdropRenderer is owned by Renderer and called by RendererSystem.
 * ============================================================================
 */

#include <SDL.h>

#include "Engine/Resources/BackdropDefinition.h"

namespace Game
{
    class TextureManager;
    class WorldGrid;

    class BackdropRenderer
    {
    public:
        explicit BackdropRenderer(SDL_Renderer* renderer);

        void SetTextureManager(TextureManager* textureManager)
        {
            m_textureManager = textureManager;
        }

        /**
         * @brief Render a scene-wide/global backdrop once per frame.
         *
         * Uses WorldGrid::globalBackdropId and fills the logical gameplay area.
         * This is intended for biome / room / scene backdrops that should not
         * be clipped to chunk bounds.
         */
        void RenderGlobal(const WorldGrid& world, int cameraX, int cameraY);

    private:
        void RenderGlobalLayer(const BackdropLayerDefinition& layer,
                               SDL_Texture* texture,
                               int viewportW,
                               int viewportH,
                               int cameraX,
                               int cameraY);

        void RenderCoverLayer(const BackdropLayerDefinition& layer,
                              SDL_Texture* texture,
                              int viewportW,
                              int viewportH,
                              int cameraX,
                              int cameraY);

        void RenderTileXLayer(const BackdropLayerDefinition& layer,
                              SDL_Texture* texture,
                              int viewportW,
                              int viewportH,
                              int cameraX,
                              int cameraY);

        void RenderTileXYLayer(const BackdropLayerDefinition& layer,
                               SDL_Texture* texture,
                               int viewportW,
                               int viewportH,
                               int cameraX,
                               int cameraY);


    private:
        SDL_Renderer* m_renderer = nullptr;
        TextureManager* m_textureManager = nullptr;
    };
}