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

        // ---------------------------------------------------------------------
        // 2. Render sprite entities (foreground)
        // ---------------------------------------------------------------------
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
                if (!sheet)
                {
                    overlay.LogError(
                        "renderer",
                        "Entity " + std::to_string(e.id) +
                        " has NULL SpriteSheet pointer."
                    );
                    return;
                }

                if (!sheet->texture)
                {
                    overlay.LogError(
                        "renderer",
                        "Entity " + std::to_string(e.id) +
                        " has NULL sprite.texture."
                    );
                    return;
                }

                if (sheet->frames.empty())
                {
                    overlay.LogError(
                        "renderer",
                        "Entity " + std::to_string(e.id) +
                        " has empty frames[] in SpriteSheet."
                    );
                    return;
                }

                if (sprite.currentFrame < 0 ||
                    sprite.currentFrame >= static_cast<int>(sheet->frames.size()))
                {
                    overlay.LogError(
                        "renderer",
                        "Entity " + std::to_string(e.id) +
                        " has invalid currentFrame index."
                    );
                    return;
                }

                // ------------------------------------------------------------
                // World → screen
                // ------------------------------------------------------------
                const float screenX = transform.x - camX;
                const float screenY = transform.y - camY;

                // ------------------------------------------------------------
                // Source rect (frame slicing)
                // ------------------------------------------------------------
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

                // ------------------------------------------------------------
                // Scaling
                // ------------------------------------------------------------
                const float scaleX = sprite.scaleX;
                const float scaleY = sprite.scaleY;

                const int scaledW = static_cast<int>(sheet->frameWidth  * scaleX);
                const int scaledH = static_cast<int>(sheet->frameHeight * scaleY);

                // ------------------------------------------------------------
                // Feet-based vertical correction
                // ------------------------------------------------------------
                const float frameH = static_cast<float>(sheet->frameHeight);
                const float feetOffset = sprite.feetOffsetFromBottom;
                const float feetFromTop = frameH - feetOffset;
                const float deltaFeet = (scaleY - 1.0f) * feetFromTop;

                // ------------------------------------------------------------
                // Final draw position
                // ------------------------------------------------------------
                const int drawX = static_cast<int>(screenX - scaledW * sprite.pivotX);
                const int drawY = static_cast<int>(screenY - deltaFeet);

                SDL_Rect dst{
                    drawX,
                    drawY,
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
                        " pos=(" + std::to_string(transform.x) + "," +
                                   std::to_string(transform.y) + ")" +
                        " screen=(" + std::to_string(drawX) + "," +
                                      std::to_string(drawY) + ")" +
                        " frame=" + std::to_string(sprite.currentFrame)
                    );
                }
            }
        );
    }
} // namespace Game
