
/**
 * ============================================================================
 * @file RendererSystem.cpp
 * @brief Unified world→screen projection for tiles and sprites.
 *
 * KEY ARCHITECTURAL CONTRACT
 * --------------------------
 * • Transform.x / Transform.y represent FEET in WORLD SPACE (pixels)
 * • Camera.GetX/Y() return the CAMERA CENTER in WORLD SPACE (pixels)
 * • TileRenderer expects CAMERA TOP‑LEFT in WORLD SPACE (pixels)
 *
 * Therefore:
 *   camLeft = camCenterX - (screenWidth  / 2)
 *   camTop  = camCenterY - (screenHeight / 2)
 *
 * All rendering (tiles + sprites) must subtract camLeft/camTop.
 *
 * This ensures:
 *   • Tiles and sprites share the same coordinate system
 *   • No east/west drift
 *   • No vertical misalignment
 *   • Feet‑anchored sprites line up with collision tiles
 * ============================================================================
 */
#include "ECS/Systems/RendererSystem.h"

#include "Engine/Rendering/Renderer.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/TileRenderer.h"

#include "Game/World/WorldGrid.h"

#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/TransformComponent.h"

#include "Engine/DebugSystem/DebugOverlay.h"

#include <SDL2/SDL.h>
namespace Game
{
    void RendererSystem::Update(ECS::EntityRegistry& /*registry*/,
                                ECS::ComponentManager& components,
                                float /*dt*/)
    {
        auto& overlay = DebugOverlay::Get();
        const auto& logCfg = overlay.GetConfig().logging;

        // ---------------------------------------------------------------------
        // Validate dependencies
        // ---------------------------------------------------------------------
        if (!m_renderer || !m_camera || !m_world || !m_tileRenderer)
        {
            overlay.LogError("renderer",
                "RendererSystem: Missing renderer/camera/world/tileRenderer.");
            return;
        }

        SDL_Renderer* sdl = m_renderer->GetSDLRenderer();

        // ---------------------------------------------------------------------
        // CAMERA: Convert from CENTER → TOP‑LEFT in world space
        //
        // Camera.GetX/Y() return the camera CENTER in world pixels.
        // TileRenderer and sprite projection require TOP‑LEFT.
        // ---------------------------------------------------------------------

        int screenW = 0, screenH = 0;
        SDL_GetRendererOutputSize(sdl, &screenW, &screenH);

        const float camLeft = m_camera->GetX();  // already top-left
        const float camTop  = m_camera->GetY();  // already top-left

        // ---------------------------------------------------------------------
        // 1. Render tilemap chunks (background)
        // ---------------------------------------------------------------------
        const int chunksX = m_world->GetChunkCountX();
        const int chunksY = m_world->GetChunkCountY();

        for (int cy = 0; cy < chunksY; ++cy)
        {
            for (int cx = 0; cx < chunksX; ++cx)
            {
                const Tilemap* chunk = m_world->GetChunk(cx, cy);
                if (!chunk)
                    continue;

                // TileRenderer expects camera TOP‑LEFT in world pixels
                m_tileRenderer->RenderTilemap(
                    *chunk,
                    static_cast<int>(camLeft),
                    static_cast<int>(camTop)
                );
            }
        }

        // ---------------------------------------------------------------------
        // 2. Render sprite entities (foreground)
        // ---------------------------------------------------------------------
        components.ForEach<ECS::SpriteComponent>(
            [&](ECS::Entity e, ECS::SpriteComponent& sprite)
            {
                if (!components.Has<ECS::TransformComponent>(e))
                {
                    overlay.LogError("renderer",
                        "Entity " + std::to_string(e.id) +
                        " has SpriteComponent but no TransformComponent.");
                    return;
                }

                auto& transform = components.Get<ECS::TransformComponent>(e);
                const SpriteSheet* sheet = sprite.sheet;

                if (!sheet || !sheet->texture || sheet->frames.empty())
                {
                    overlay.LogError("renderer",
                        "Entity " + std::to_string(e.id) +
                        " has invalid SpriteSheet.");
                    return;
                }

                // -----------------------------------------------------------------
                // WORLD → SCREEN (feet‑anchored)
                //
                // Transform.x/y = FEET in world space.
                // Subtract camera TOP‑LEFT to convert to screen space.
                // -----------------------------------------------------------------
                const float screenFeetX = transform.x - camLeft;
                const float screenFeetY = transform.y - camTop;

                // -----------------------------------------------------------------
                // Source rect (frame slicing)
                // -----------------------------------------------------------------
                const int frameIndex = sheet->frames[sprite.currentFrame];

                int texW = 0, texH = 0;
                SDL_QueryTexture(sheet->texture, nullptr, nullptr, &texW, &texH);

                const int columns = texW / sheet->frameWidth;

                SDL_Rect src{
                    (frameIndex % columns) * sheet->frameWidth,
                    (frameIndex / columns) * sheet->frameHeight,
                    sheet->frameWidth,
                    sheet->frameHeight
                };

                // -----------------------------------------------------------------
                // Scaling
                // -----------------------------------------------------------------
                const float scaleX = sprite.scaleX;
                const float scaleY = sprite.scaleY;

                const int scaledW = static_cast<int>(sheet->frameWidth  * scaleX);
                const int scaledH = static_cast<int>(sheet->frameHeight * scaleY);

                // -----------------------------------------------------------------
                // FEET‑ANCHORED RENDERING
                //
                // feetOffsetFromBottom = how many source pixels above the bottom
                //                        the character's actual feet are drawn.
                //
                // drawTopY = screenFeetY - (feetFromTop * scaleY)
                //
                // Horizontal pivot (pivotX) still applies normally.
                // -----------------------------------------------------------------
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
                        " frame=" + std::to_string(sprite.currentFrame));
                }
            }
        );
    }
} // namespace Game

