/**
 * ============================================================================
 * @file BackdropRenderer.cpp
 * @brief Implementation of multi-layer parallax backdrop rendering.
 *
 * OVERVIEW
 * --------
 * BackdropRenderer draws backdrop stacks in camera space before all tile
 * and entity rendering. It supports:
 *
 *   • multi-layer backdrop stacks
 *   • per-layer parallax
 *   • cover (fullscreen) rendering
 *   • horizontal tiling (tile_x)
 *   • full tiling (tile_xy)
 *   • logical resolution alignment
 *
 * Backdrops are NOT chunk-based. They are:
 *   • scene-level (WorldGrid.globalBackdropId)
 *   • camera-driven
 *   • independent of world size
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * BackdropRenderer is owned by Renderer and invoked by RendererSystem
 * as a pre-tile rendering pass.
 *
 * It depends on:
 *   • BackdropRegistry (stack definitions)
 *   • TextureManager (texture lookup)
 *   • SDL_Renderer (draw calls)
 *
 * It does NOT:
 *   • Load JSON (SystemLoader responsibility)
 *   • Decide which backdrop to use (GameLoader / biome system)
 *   • Interact with ECS or gameplay systems
 *
 * RENDER PIPELINE POSITION
 * ------------------------
 * Render order:
 *
 *   1. BackdropRenderer::RenderGlobal()
 *   2. TileRenderer (tile layers)
 *   3. RendererSystem (entities, UI, etc.)
 *
 * LAYER BEHAVIOR
 * --------------
 * Each backdrop stack contains ordered layers:
 *
 *   far → mid → near
 *
 * Each layer defines:
 *   • texture
 *   • render mode
 *   • parallax factors
 *
 * Supported modes:
 *
 *   COVER   → Scaled to fill viewport (aspect preserved, overscan applied)
 *   TILE_X  → Repeats horizontally, fills vertical space
 *   TILE_XY → Repeats in both directions
 *
 * PARALLAX MODEL
 * --------------
 * Parallax is applied as:
 *
 *   offset = cameraPosition * parallaxFactor
 *
 * Lower values (e.g. 0.1):
 *   → move slower → appear farther away
 *
 * Higher values (e.g. 0.6):
 *   → move faster → appear closer
 *
 * CLIPPING & ALIGNMENT
 * --------------------
 * • All rendering is clipped to the logical gameplay viewport
 * • Uses SDL_RenderGetLogicalSize for resolution consistency
 * • Prevents overscan layers from leaking outside the play area
 *
 * ============================================================================
 */

#include "BackdropRenderer.h"

#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/Resources/BackdropRegistry.h"

#include "Game/World/WorldGrid.h"
#include "Game/World/Tilemap.h"

namespace Game
{
    BackdropRenderer::BackdropRenderer(SDL_Renderer* renderer)
        : m_renderer(renderer)
    {
    }

    void BackdropRenderer::RenderGlobal(const WorldGrid& world, int cameraX, int cameraY)
    {
        auto& overlay = DebugOverlay::Get();

        if (!m_renderer)
        {
            overlay.LogError("Rendering", "BackdropRenderer: SDL_Renderer is NULL.");
            return;
        }

        if (!m_textureManager)
        {
            overlay.LogError("Rendering", "BackdropRenderer: TextureManager is NULL.");
            return;
        }

        if (world.globalBackdropId <= 0)
            return;

        const auto& stack = BackdropRegistry::Get(world.globalBackdropId);

        int logicalW = 0;
        int logicalH = 0;
        SDL_RenderGetLogicalSize(m_renderer, &logicalW, &logicalH);

        if (logicalW <= 0 || logicalH <= 0)
            SDL_GetRendererOutputSize(m_renderer, &logicalW, &logicalH);

        if (logicalW <= 0 || logicalH <= 0)
            return;

        SDL_Rect clipRect{0, 0, logicalW, logicalH};
        SDL_RenderSetClipRect(m_renderer, &clipRect);
        
        // Layers are authored back-to-front.
        for (const auto& layer : stack.layers)
        {
            SDL_Texture* texture = m_textureManager->GetTexture(layer.textureId);
            if (!texture)
                continue;
        
            RenderGlobalLayer(layer, texture, logicalW, logicalH, cameraX, cameraY);
        }
        
        SDL_RenderSetClipRect(m_renderer, nullptr);
    }

    void BackdropRenderer::RenderGlobalLayer(const BackdropLayerDefinition& layer,
                                             SDL_Texture* texture,
                                             int viewportW,
                                             int viewportH,
                                             int cameraX,
                                             int cameraY)
    {
        switch (layer.mode)
        {
            case BackdropRenderMode::TileX:
                RenderTileXLayer(layer, texture, viewportW, viewportH, cameraX, cameraY);
                break;

            case BackdropRenderMode::TileXY:
                RenderTileXYLayer(layer, texture, viewportW, viewportH, cameraX, cameraY);
                break;

            case BackdropRenderMode::Cover:
            default:
                RenderCoverLayer(layer, texture, viewportW, viewportH, cameraX, cameraY);
                break;
        }
    }

    void BackdropRenderer::RenderCoverLayer(const BackdropLayerDefinition& layer,
                                            SDL_Texture* texture,
                                            int viewportW,
                                            int viewportH,
                                            int cameraX,
                                            int cameraY)
    {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &texW, &texH);

        if (texW <= 0 || texH <= 0 || viewportW <= 0 || viewportH <= 0)
            return;

        const float scaleX = static_cast<float>(viewportW) / static_cast<float>(texW);
        const float scaleY = static_cast<float>(viewportH) / static_cast<float>(texH);
        const float scale = ((scaleX > scaleY) ? scaleX : scaleY) * layer.overscan;

        const int drawW = static_cast<int>(texW * scale);
        const int drawH = static_cast<int>(texH * scale);

        const int px = static_cast<int>(cameraX * layer.parallaxX);
        const int py = static_cast<int>(cameraY * layer.parallaxY);

        SDL_Rect dst{
            (viewportW - drawW) / 2 - px,
            (viewportH - drawH) / 2 - py,
            drawW,
            drawH
        };

        SDL_RenderCopy(m_renderer, texture, nullptr, &dst);
    }

    void BackdropRenderer::RenderTileXLayer(const BackdropLayerDefinition& layer,
                                            SDL_Texture* texture,
                                            int viewportW,
                                            int viewportH,
                                            int cameraX,
                                            int cameraY)
    {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &texW, &texH);

        if (texW <= 0 || texH <= 0 || viewportW <= 0 || viewportH <= 0)
            return;

        // Scale horizontal parallax strips to fill the gameplay height.
        const float scale = static_cast<float>(viewportH) / static_cast<float>(texH);

        const int drawW = static_cast<int>(texW * scale);
        const int drawH = viewportH;

        if (drawW <= 0 || drawH <= 0)
            return;

        const int px = static_cast<int>(cameraX * layer.parallaxX);
        const int py = static_cast<int>(cameraY * layer.parallaxY);

        int startX = -(px % drawW);
        if (startX > 0)
            startX -= drawW;

        const int y = -py;

        for (int x = startX; x < viewportW; x += drawW)
        {
            SDL_Rect dst{
            x,
            y,
            drawW,
            drawH
            };

        SDL_RenderCopy(m_renderer, texture, nullptr, &dst);
    }
}

    void BackdropRenderer::RenderTileXYLayer(const BackdropLayerDefinition& layer,
                                             SDL_Texture* texture,
                                             int viewportW,
                                             int viewportH,
                                             int cameraX,
                                             int cameraY)
    {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &texW, &texH);

        if (texW <= 0 || texH <= 0 || viewportW <= 0 || viewportH <= 0)
            return;

        const int px = static_cast<int>(cameraX * layer.parallaxX);
        const int py = static_cast<int>(cameraY * layer.parallaxY);

        int startX = -(px % texW);
        int startY = -(py % texH);

        if (startX > 0)
            startX -= texW;
        if (startY > 0)
            startY -= texH;

        for (int y = startY; y < viewportH; y += texH)
        {
            for (int x = startX; x < viewportW; x += texW)
            {
                SDL_Rect dst{x, y, texW, texH};
                SDL_RenderCopy(m_renderer, texture, nullptr, &dst);
            }
        }
    }
}