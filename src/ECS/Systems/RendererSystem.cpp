/**
 * ============================================================================
 * @file RendererSystem.cpp
 * @brief Unified world→screen projection for tiles, sprites, overlays, and debug.
 *
 * CORE COORDINATE CONTRACT
 * ------------------------
 * • Transform.x / Transform.y represent FEET in WORLD SPACE (pixels)
 * • Camera.GetX/Y() return the CAMERA TOP‑LEFT in WORLD SPACE (pixels)
 * • TileRenderer expects CAMERA TOP‑LEFT in WORLD SPACE (pixels)
 *
 * LAYER SYSTEM INTEGRATION (SCRUM‑239)
 * ------------------------------------
 * RendererSystem is the single owner of the render pipeline.
 * All draw order is driven by LayerRegistry (SceneLayerSchema.json):
 *
 *  - background  (Tile)
 *  - terrain     (Tile)
 *  - entities    (Entity)
 *  - overlay     (Overlay)
 *  - debug       (Debug)
 *
 * Rules:
 *  - Only layers with visible == true are rendered (except debug, which is
 *    additionally gated by debug overlay config).
 *  - SpriteComponent.layerName must match LayerDefinition.id (e.g. "entities").
 *  - Tile layers are rendered via TileRenderer on a per‑layer basis.
 *  - Entities are rendered only on layers with type == LayerType::Entity.
 *  - Debug layers are treated as first‑class layers and rendered last by order.
 *
 * This file must NOT define any hard‑coded layer ordering. All ordering,
 * visibility, and parallax come from LayerRegistry.
 *
 * ============================================================================
 */
#include "RendererSystem.h"

#include "Engine/Rendering/Renderer.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/TileRenderer.h"
#include "Engine/Rendering/BackdropRenderer.h"

#include "Game/World/WorldGrid.h"
#include "Game/World/RoomGraph.h"
#include "Game/World/WorldNode.h"
#include "Game/World/Lightmap.h"
#include "Game/System/SystemLoader/SystemLoader.h"

#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/TransformComponent.h"

#include "Engine/DebugSystem/DebugOverlay.h"

#include <algorithm>

#include <SDL2/SDL.h>

namespace Game
{
    namespace
    {
        /**
         * @brief Render all sprite entities assigned to a specific layer.
         *
         * This respects:
         *  - feet‑anchored world→screen projection
         *  - SpriteComponent.scaleX / scaleY
         *  - SpriteComponent.pivotX
         *  - SpriteComponent.feetOffsetFromBottom
         *
         * @param components ECS component manager
         * @param overlay    Debug overlay (for logging)
         * @param sdl        SDL renderer
         * @param layerId    LayerRegistry id (e.g. "entities")
         * @param camLeft    camera top‑left X in world space
         * @param camTop     camera top‑left Y in world space
         * @param parallaxX  parallax factor X for this layer
         * @param parallaxY  parallax factor Y for this layer
         */
        void RenderEntitiesForLayer(ECS::EntityRegistry& registry,
                                    ECS::ComponentManager& components,
                                    DebugOverlay& overlay,
                                    SDL_Renderer* sdl,
                                    const std::string& layerId,
                                    float camLeft,
                                    float camTop,
                                    float parallaxX,
                                    float parallaxY,
                                    const WorldNode* activeNode,
                                    int tileW,
                                    int tileH)
        {
            const auto& logCfg = overlay.GetConfig().logging;
            components.ForEach<ECS::SpriteComponent>(
                [&](ECS::Entity e, ECS::SpriteComponent& sprite)
                {
                     if (!registry.IsAlive(e))
                 return;
                    if (sprite.layerName != layerId)
                        return;

                    if (!components.Has<ECS::TransformComponent>(e))
                    {
                        overlay.LogError("renderer",
                            "Entity " + std::to_string(e.id) +
                            " has SpriteComponent but no TransformComponent.");
                        return;
                    }

                    auto& transform = components.Get<ECS::TransformComponent>(e);

                    if (activeNode && tileW > 0 && tileH > 0)
                    {
                        const float roomMinX = static_cast<float>(activeNode->worldTileX * tileW);
                        const float roomMinY = static_cast<float>(activeNode->worldTileY * tileH);

                        const float roomMaxX =
                            roomMinX + static_cast<float>(activeNode->widthTiles * tileW);

                        const float roomMaxY =
                            roomMinY + static_cast<float>(activeNode->heightTiles * tileH);

                        if (transform.x < roomMinX || transform.x >= roomMaxX ||
                            transform.y < roomMinY || transform.y >= roomMaxY)
                        {
                            return;
                        }
                    }

                    const SpriteSheet* sheet = sprite.sheet;

                    if (!sheet || !sheet->texture || sheet->frames.empty())
                    {
                        overlay.LogError("renderer",
                            "Entity " + std::to_string(e.id) +
                            " has invalid SpriteSheet.");
                        return;
                    }

                    // WORLD → SCREEN (feet‑anchored, with parallax)
                    const float parallaxCamLeft = camLeft * parallaxX;
                    const float parallaxCamTop  = camTop  * parallaxY;

                    const float screenFeetX = transform.x - parallaxCamLeft;
                    const float screenFeetY = transform.y - parallaxCamTop;

                    if (sprite.currentFrame < 0 ||
                        sprite.currentFrame >= static_cast<int>(sheet->frames.size()))
                    {
                        overlay.LogError("renderer",
                            "Entity " + std::to_string(e.id) +
                            " has out-of-range currentFrame.");
                        return;
                    }

                    // Source rect
                    const int frameIndex = sheet->frames[sprite.currentFrame];

                    int texW = 0, texH = 0;
                    SDL_QueryTexture(sheet->texture, nullptr, nullptr, &texW, &texH);

                    if (sheet->frameWidth <= 0 || sheet->frameHeight <= 0 || texW <= 0)
                    {
                        overlay.LogError("renderer",
                            "Entity " + std::to_string(e.id) +
                            " has invalid texture/frame dimensions.");
                        return;
                    }

                    const int columns = texW / sheet->frameWidth;

                    if (columns <= 0)
                    {
                        overlay.LogError("renderer",
                            "Entity " + std::to_string(e.id) +
                            " has invalid frame column count.");
                        return;
                    }

                    SDL_Rect src{
                        (frameIndex % columns) * sheet->frameWidth,
                        (frameIndex / columns) * sheet->frameHeight,
                        sheet->frameWidth,
                        sheet->frameHeight
                    };

                    // Scaling
                    const float scaleX = sprite.scaleX;
                    const float scaleY = sprite.scaleY;

                    const int scaledW = static_cast<int>(sheet->frameWidth  * scaleX);
                    const int scaledH = static_cast<int>(sheet->frameHeight * scaleY);

                    // Feet‑anchored vertical placement
                    const float frameH = static_cast<float>(sheet->frameHeight);
                    const float feetOffset = sprite.feetOffsetFromBottom;

                    const float feetFromTop      = frameH - feetOffset;
                    const float feetFromTopWorld = feetFromTop * scaleY;

                    const float drawTopY  = screenFeetY - feetFromTopWorld;
                    const float drawLeftX = screenFeetX - scaledW * sprite.pivotX;

                    SDL_Rect dst{
                        static_cast<int>(drawLeftX),
                        static_cast<int>(drawTopY),
                        scaledW,
                        scaledH
                    };

                    SDL_RenderCopyEx(
                        sdl,
                        sheet->texture,
                        &src,
                        &dst,
                        sprite.rotation,
                        nullptr,
                        SDL_FLIP_NONE
                    );

                    if (logCfg.animation && e.id == logCfg.targetEntity)
                    {
                        overlay.LogInfo("renderer",
                            "Draw e=" + std::to_string(e.id) +
                            " feet=(" + std::to_string(transform.x) + "," +
                                        std::to_string(transform.y) + ")" +
                            " top=(" + std::to_string(drawLeftX) + "," +
                                        std::to_string(drawTopY) + ")" +
                            " frame=" + std::to_string(sprite.currentFrame) +
                            " layer=" + layerId);
                    }
                }
            );
        }
    } // anonymous namespace

    SDL_Renderer* RendererSystem::GetSDLRenderer() const
    {
        return m_renderer ? m_renderer->GetSDLRenderer() : nullptr;
    }

    Engine::FontSystem* RendererSystem::GetFontSystem() const
    {
        return m_renderer ? &m_renderer->GetFontSystem() : nullptr;
    }

    void RendererSystem::GetLogicalSize(int& w, int& h) const
    {
        SDL_Renderer* sdl = GetSDLRenderer();
        if (!sdl) { w = 0; h = 0; return; }
        SDL_RenderGetLogicalSize(sdl, &w, &h);
        if (w == 0)
            SDL_GetRendererOutputSize(sdl, &w, &h);
    }

    void RendererSystem::DrawFilledRect(const SDL_Rect& rect, SDL_Color color) const
    {
        SDL_Renderer* sdl = GetSDLRenderer();
        if (!sdl) return;
        SDL_SetRenderDrawBlendMode(sdl,
            color.a < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(sdl, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(sdl, &rect);
    }

    void RendererSystem::DrawRect(const SDL_Rect& rect, SDL_Color color) const
    {
        SDL_Renderer* sdl = GetSDLRenderer();
        if (!sdl) return;
        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(sdl, color.r, color.g, color.b, color.a);
        SDL_RenderDrawRect(sdl, &rect);
    }

    void RendererSystem::DrawTextCentered(const std::string& fontId,
                                          const std::string& text,
                                          const SDL_Rect&    bounds,
                                          SDL_Color          color) const
    {
        Engine::FontSystem* fonts = GetFontSystem();
        if (fonts && fonts->HasFont(fontId))
            fonts->DrawTextCentered(fontId, text, bounds, color);
    }

    void RendererSystem::DrawTextureCentered(SDL_Texture* texture, const SDL_Rect& bounds) const
    {
        if (!texture)
            return;

        SDL_Renderer* sdl = GetSDLRenderer();
        if (!sdl)
            return;

        int texW = 0, texH = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &texW, &texH);

        SDL_Rect dst;
        dst.w = texW;
        dst.h = texH;

        // Center inside bounds
        dst.x = bounds.x + (bounds.w - texW) / 2;
        dst.y = bounds.y + (bounds.h - texH) / 2;

        SDL_RenderCopy(sdl, texture, nullptr, &dst);
    }

    void RendererSystem::DrawTexture(SDL_Texture* texture,
                                     const SDL_Rect* src,
                                     const SDL_Rect& dst) const
    {
        if (!texture)
            return;

        SDL_Renderer* sdl = GetSDLRenderer();
        if (!sdl)
            return;

        SDL_RenderCopy(sdl, texture, src, &dst);
    }

    void RendererSystem::SetTileRenderer(TileRenderer* tr)
    {
        m_tileRenderer = tr;

        if (m_tileRenderer)
            m_tileRenderer->SetLightmap(m_lightmap);
    }

    void RendererSystem::SetLightmap(const Lightmap* lightmap)
    {
        m_lightmap = lightmap;

        if (m_tileRenderer)
            m_tileRenderer->SetLightmap(m_lightmap);
    }

    void RendererSystem::Update(ECS::EntityRegistry& registry,
                                ECS::ComponentManager& components,
                                float /*dt*/)
    {
        auto& overlay = DebugOverlay::Get();
        const auto& logCfg = overlay.GetConfig().logging;

        // ---------------------------------------------------------------------
        // Validate dependencies
        // ---------------------------------------------------------------------
        if (!m_renderer || !m_camera || !m_world || !m_tileRenderer || !m_backdropRenderer)
        {
            overlay.LogError("renderer",
                "RendererSystem: Missing renderer/camera/world/tileRenderer/backdropRenderer.");
            return;
        }

        SDL_Renderer* sdl = m_renderer->GetSDLRenderer();

        // ---------------------------------------------------------------------
        // CAMERA: Already returns TOP‑LEFT in world space
        // ---------------------------------------------------------------------

        const float camLeft = m_camera->GetX();  // already top-left
        const float camTop  = m_camera->GetY();  // already top-left

        // ---------------------------------------------------------------------
        // GLOBAL BACKDROP PASS
        // ---------------------------------------------------------------------
        m_backdropRenderer->RenderGlobal(
            *m_world,
            static_cast<int>(camLeft),
            static_cast<int>(camTop)
        );

        // ---------------------------------------------------------------------
        // LAYER‑DRIVEN RENDER PIPELINE (single source of truth: LayerRegistry)
        // ---------------------------------------------------------------------
        const LayerRegistry& layerRegistry = SystemLoader::GetLayerRegistry();
        const auto& ordered = layerRegistry.GetOrderedLayers();

        for (const auto& layerInfo : ordered)
        {
            // Skip invisible layers (debug handled separately)
            if (!layerInfo.visible && layerInfo.type != "Debug")
                continue;

            const float parallaxX = layerInfo.parallaxX;
            const float parallaxY = layerInfo.parallaxY;

            // -------------------------------------------------------------
            // TILE LAYERS
            // -------------------------------------------------------------
            if (layerInfo.type == "Tile")
            {
                const Tilemap* activeMap = nullptr;
            
                if (m_roomGraph && !m_roomGraph->IsEmpty())
                {
                    const WorldNode* activeNode = m_roomGraph->GetActiveNode();
            
                    if (activeNode)
                    {
                        const int tileW = activeNode->widthTiles > 0 && m_world
                            ? m_world->GetWorldWidthPx() / std::max(1, m_world->GetChunkCountX()) / activeNode->widthTiles
                            : 16;
                        
                        const int tileH = activeNode->heightTiles > 0 && m_world
                            ? m_world->GetWorldHeightPx() / std::max(1, m_world->GetChunkCountY()) / activeNode->heightTiles
                            : 16;
                        
                        activeMap = m_world->GetTilemapAtWorld(
                            activeNode->worldTileX * tileW,
                            activeNode->worldTileY * tileH
                    );
                    }
                }
            
                if (activeMap)
                {
                    m_tileRenderer->RenderTileLayer(
                        *activeMap,
                        layerInfo.id,
                        static_cast<int>(camLeft),
                        static_cast<int>(camTop),
                        parallaxX,
                        parallaxY
                    );
                }
                else
                {
                    m_tileRenderer->RenderTileLayer(
                        *m_world,
                        layerInfo.id,
                        static_cast<int>(camLeft),
                        static_cast<int>(camTop),
                        parallaxX,
                        parallaxY
                    );
                }
            
                continue;
            }

            // -------------------------------------------------------------
            // ENTITY LAYERS
            // -------------------------------------------------------------
            if (layerInfo.type == "Entity")
            {
                const WorldNode* activeNode =
                    (m_roomGraph && !m_roomGraph->IsEmpty())
                        ? m_roomGraph->GetActiveNode()
                        : nullptr;
                
                        int tileW = 0;
                        int tileH = 0;
                        
                        if (m_world && m_roomGraph && !m_roomGraph->IsEmpty())
                        {
                            const WorldNode* node = m_roomGraph->GetActiveNode();
                        
                            if (node && node->widthTiles > 0 && node->heightTiles > 0)
                            {
                                const int chunkW =
                                    m_world->GetWorldWidthPx() / std::max(1, m_world->GetChunkCountX());
                        
                                const int chunkH =
                                    m_world->GetWorldHeightPx() / std::max(1, m_world->GetChunkCountY());
                        
                                tileW = chunkW / node->widthTiles;
                                tileH = chunkH / node->heightTiles;
                            }
                        }
                
                RenderEntitiesForLayer(
                    registry,
                    components,
                    overlay,
                    sdl,
                    layerInfo.id,
                    camLeft,
                    camTop,
                    parallaxX,
                    parallaxY,
                    activeNode,
                    tileW,
                    tileH
            );
                continue;
            }

            // -------------------------------------------------------------
            // OVERLAY LAYERS (future expansion)
            // -------------------------------------------------------------
            if (layerInfo.type == "Overlay")
            {
                // Placeholder — no overlay renderer yet
                continue;
            }

            // -------------------------------------------------------------
            // DEBUG LAYERS
            // -------------------------------------------------------------
            if (layerInfo.type == "Debug")
            {
                // Your DebugOverlay does NOT support per-layer debug rendering.
                // It only has a global Draw() or Render() call.
                overlay.Draw(sdl);
                continue;
            }

            // -------------------------------------------------------------
            // UNKNOWN LAYER TYPE
            // -------------------------------------------------------------
            overlay.LogError("renderer",
                "RendererSystem: Unknown layer type '" + layerInfo.type +
                "' for layer id '" + layerInfo.id + "'");

            // ---------------------------------------------------------------------
            // DEBUG: Lighting Visualization
            // ---------------------------------------------------------------------
            const auto& debugCfg = Game::DebugOverlay::Get().GetConfig();
            
            if (debugCfg.rendering.showLightmap &&
                m_lightmap &&
                m_renderer &&
                m_camera &&
                m_tileRenderer)
            {
                SDL_Renderer* sdl = m_renderer->GetSDLRenderer();
            
                const int tileW = m_tileRenderer->GetTileWidth();
                const int tileH = m_tileRenderer->GetTileHeight();
            
                const int camX = static_cast<int>(m_camera->GetX());
                const int camY = static_cast<int>(m_camera->GetY());
            
                // Guard against uninitialized tile size
                if (tileW <= 0 || tileH <= 0)
                    return;
            
                for (int y = 0; y < m_lightmap->GetHeight(); ++y)
                {
                    for (int x = 0; x < m_lightmap->GetWidth(); ++x)
                    {
                        const float value = m_lightmap->Get(x, y);
                        const Uint8 intensity = static_cast<Uint8>(value * 255.0f);
            
                        SDL_SetRenderDrawColor(sdl, intensity, intensity, intensity, 120);
            
                        SDL_Rect rect;
                        rect.x = x * tileW - camX;
                        rect.y = y * tileH - camY;
                        rect.w = tileW;
                        rect.h = tileH;
            
                        SDL_RenderFillRect(sdl, &rect);
            
                        // Cell border
                        SDL_SetRenderDrawColor(sdl, 255, 0, 0, 80);
                        SDL_RenderDrawRect(sdl, &rect);
                    }
                }
            }
        }

    }
} // namespace Game