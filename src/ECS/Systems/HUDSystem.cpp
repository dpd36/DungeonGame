#include "HUDSystem.h"

#include <algorithm>
#include <string>
#include <SDL2/SDL.h>

/**
 * ============================================================================
 * @file HUDSystem.cpp
 * @brief Renders the minimal HUD v1 health bar.
 *
 * HUD V1 DESIGN
 * -------------
 * The first HUD pass is intentionally minimal:
 *
 *   - Top-left health bar only
 *   - No inventory
 *   - No stamina
 *   - No currency
 *   - No boss UI
 *
 * This keeps the HUD readable while preserving the game's pixel-art atmosphere.
 *
 * ============================================================================
 */

namespace ECS
{
    void HUDSystem::Update(EntityRegistry& registry,
                           ComponentManager& components,
                           float /*dt*/)
    {
        if (!m_renderer)
            return;

        Entity localPlayer{};
        bool foundPlayer = false;

        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag& tag)
            {
                if (foundPlayer)
                    return;

                if (!tag.isLocal)
                    return;

                if (!registry.IsAlive(e))
                    return;

                if (!components.Has<HealthComponent>(e))
                    return;

                localPlayer = e;
                foundPlayer = true;
            }
        );

        if (!foundPlayer)
            return;

        const auto& health = components.Get<HealthComponent>(localPlayer);
        DrawHealthBar(health);
    }

    void HUDSystem::DrawHealthBar(const HealthComponent& health) const
    {
        SDL_Renderer* sdl = m_renderer->GetSDLRenderer();
        if (!sdl)
            return;

        const int maxHP = std::max(health.maxHP, 1);
        const int currentHP = std::clamp(health.current, 0, maxHP);

        const float ratio =
            static_cast<float>(currentHP) / static_cast<float>(maxHP);

        // ---------------------------------------------------------------------
        // Layout: minimal Style B top-left HUD.
        // ---------------------------------------------------------------------
        constexpr int x = 16;
        constexpr int y = 16;

        constexpr int outerW = 164;
        constexpr int outerH = 22;

        constexpr int padding = 3;

        constexpr int innerW = outerW - padding * 2;
        constexpr int innerH = outerH - padding * 2;

        const int fillW = static_cast<int>(innerW * ratio);

        SDL_Rect outer{
            x,
            y,
            outerW,
            outerH
        };

        SDL_Rect innerBg{
            x + padding,
            y + padding,
            innerW,
            innerH
        };

        SDL_Rect fill{
            x + padding,
            y + padding,
            fillW,
            innerH
        };

        // ---------------------------------------------------------------------
        // Colors: dark fantasy minimal palette.
        // ---------------------------------------------------------------------
        const SDL_Color shadowColor{0, 0, 0, 160};
        const SDL_Color borderColor{109, 90, 58, 255};
        const SDL_Color innerColor {20, 20, 20, 220};
        const SDL_Color hpColor    {198, 40, 40, 255};

        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);

        // Shadow/backing.
        SDL_Rect shadow = outer;
        shadow.x += 2;
        shadow.y += 2;

        SDL_SetRenderDrawColor(
            sdl,
            shadowColor.r,
            shadowColor.g,
            shadowColor.b,
            shadowColor.a
        );
        SDL_RenderFillRect(sdl, &shadow);

        // Outer frame.
        SDL_SetRenderDrawColor(
            sdl,
            borderColor.r,
            borderColor.g,
            borderColor.b,
            borderColor.a
        );
        SDL_RenderFillRect(sdl, &outer);

        // Inner background.
        SDL_SetRenderDrawColor(
            sdl,
            innerColor.r,
            innerColor.g,
            innerColor.b,
            innerColor.a
        );
        SDL_RenderFillRect(sdl, &innerBg);

        // Health fill.
        SDL_SetRenderDrawColor(
            sdl,
            hpColor.r,
            hpColor.g,
            hpColor.b,
            hpColor.a
        );
        SDL_RenderFillRect(sdl, &fill);
        
        // Optional HP text.
        const std::string hpText =
        "HP " +
        std::to_string(currentHP);
        
        SDL_Rect textBounds{
            outer.x + outer.w + 10,
            outer.y + 2,
            90,
            outer.h
        };
        
        m_renderer->GetFontSystem().DrawText(
            "hud",
            hpText,
            textBounds.x,
            textBounds.y,
            SDL_Color{235, 214, 184, 255}
        );
        
        // Thin black outline.
        SDL_SetRenderDrawColor(sdl, 0, 0, 0, 255);
        SDL_RenderDrawRect(sdl, &outer);
        
        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_NONE);
    }
}