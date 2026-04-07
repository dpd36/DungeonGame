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
        if (!m_renderer)
        {
            overlay.LogError("renderer", "RendererSystem: m_renderer is NULL.");
            return;
        }
        if (!m_camera)
        {
            overlay.LogError("renderer", "RendererSystem: m_camera is NULL.");
            return;
        }
        if (!m_world)
        {
            overlay.LogError("renderer", "RendererSystem: m_world is NULL.");
            return;
        }
        if (!m_tileRenderer)
        {
            overlay.LogError("renderer", "RendererSystem: m_tileRenderer is NULL.");
            return;
        }

        SDL_Renderer* sdl = m_renderer->GetSDLRenderer();
        const float camX = m_camera->GetX();
        const float camY = m_camera->GetY();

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

                // TileRenderer now resolves tileset + textures internally
                m_tileRenderer->RenderTilemap(
                    *chunk,
                    static_cast<int>(camX),
                    static_cast<int>(camY)
                );
            }
        }

        // -----------------------------------------------------------------------------
        // 2. Render sprite entities (foreground)
        // -----------------------------------------------------------------------------
        components.ForEach<ECS::SpriteComponent>(
            [&](ECS::Entity e, ECS::SpriteComponent& sprite)
            {
                if (!components.Has<ECS::TransformComponent>(e))
                {
                    overlay.LogError(
                        "renderer",
                        "Entity " + std::to_string(e.id) +
                        " has SpriteComponent but no TransformComponent."
                    );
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

                if (sprite.currentFrame < 0 ||
                    sprite.currentFrame >= static_cast<int>(sheet->frames.size()))
                {
                    overlay.LogError("renderer",
                        "Entity " + std::to_string(e.id) +
                        " has invalid currentFrame index.");
                    return;
                }

                // ---------------------------------------------------------------------
                // WORLD → SCREEN (Transform.x/y are FEET in world space)
                // ---------------------------------------------------------------------
                const float screenFeetX = transform.x - camX;
                const float screenFeetY = transform.y - camY;

                // ---------------------------------------------------------------------
                // Source rect (frame slicing)
                // ---------------------------------------------------------------------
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

                // ---------------------------------------------------------------------
                // Scaling
                // ---------------------------------------------------------------------
                const float scaleX = sprite.scaleX;
                const float scaleY = sprite.scaleY;

                const int scaledW = static_cast<int>(sheet->frameWidth  * scaleX);
                const int scaledH = static_cast<int>(sheet->frameHeight * scaleY);

                // ---------------------------------------------------------------------
                // FEET‑ANCHORED RENDERING (THE FIX)
                //
                // feetOffsetFromBottom = how many source pixels above the bottom
                //                        the character's actual feet are drawn.
                //
                // Example:
                //   frameH = 88
                //   feetOffsetFromBottom = 18
                //   → feetFromTop = 88 - 18 = 70
                //
                // After scaling:
                //   feetFromTopWorld = 70 * scaleY
                //
                // The top of the sprite in screen space is:
                //   drawTopY = screenFeetY - feetFromTopWorld
                //
                // This makes Transform.y EXACTLY the feet in both rendering and collision.
                // ---------------------------------------------------------------------
                const float frameH = static_cast<float>(sheet->frameHeight);
                const float feetOffset = sprite.feetOffsetFromBottom;

                const float feetFromTop = frameH - feetOffset;            // source pixels
                const float feetFromTopWorld = feetFromTop * scaleY;      // world pixels

                const float drawTopY = screenFeetY - feetFromTopWorld;

                // Horizontal pivot still applies normally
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
                    overlay.LogInfo(
                        "renderer",
                        "Draw e=" + std::to_string(e.id) +
                        " feet=(" + std::to_string(transform.x) + "," +
                                    std::to_string(transform.y) + ")" +
                        " top=(" + std::to_string(drawLeftX) + "," +
                                    std::to_string(drawTopY) + ")" +
                        " frame=" + std::to_string(sprite.currentFrame)
                    );
                }
            }
        );
    }
} // namespace Game
