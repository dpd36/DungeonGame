#include "HUDSystem.h"

#include <algorithm>
#include <cmath>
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
    namespace
    {
        Uint8 Alpha(float value)
        {
            return static_cast<Uint8>(std::clamp(value, 0.0f, 255.0f));
        }
    }

     void HUDSystem::Update(EntityRegistry& registry,
                            ComponentManager& components,
                            float dt)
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

        const InventoryComponent* inventory = nullptr;
        if (components.Has<InventoryComponent>(localPlayer))
            inventory = &components.Get<InventoryComponent>(localPlayer);
        
        UpdateHealthAnimation(health, dt);
        DrawHealthBar(health, inventory);
     }
 
     void HUDSystem::UpdateHealthAnimation(const HealthComponent& health, float dt)
     {
         const int maxHP = std::max(health.maxHP, 1);
         const int currentHP = std::clamp(health.current, 0, maxHP);
 
         const float targetRatio =
             static_cast<float>(currentHP) / static_cast<float>(maxHP);
 
         if (m_lastHP < 0)
         {
             m_lastHP = currentHP;
             m_displayRatio = targetRatio;
             m_chipRatio = targetRatio;
         }
 
         if (currentHP < m_lastHP)
         {
             m_damageFlashTimer = 0.18f;
             m_displayRatio = targetRatio;
         }
         else if (currentHP > m_lastHP)
         {
             m_displayRatio = targetRatio;
             m_chipRatio = targetRatio;
         }
 
         m_lastHP = currentHP;
 
         if (m_damageFlashTimer > 0.0f)
             m_damageFlashTimer = std::max(0.0f, m_damageFlashTimer - dt);
 
         constexpr float CHIP_SHRINK_SPEED = 1.8f;
         if (m_chipRatio > m_displayRatio)
         {
             m_chipRatio -= CHIP_SHRINK_SPEED * dt;
             if (m_chipRatio < m_displayRatio)
                 m_chipRatio = m_displayRatio;
         }
         else
         {
             m_chipRatio = m_displayRatio;
         }
 
         if (targetRatio <= 0.25f)
             m_lowHealthPulseTimer += dt;
         else
             m_lowHealthPulseTimer = 0.0f;
     }
 
     void HUDSystem::DrawHealthBar(const HealthComponent& health,
                                   const InventoryComponent* inventory) const
     {
         SDL_Renderer* sdl = m_renderer->GetSDLRenderer();
         if (!sdl)
             return;
 
         const int maxHP = std::max(health.maxHP, 1);
         const int currentHP = std::clamp(health.current, 0, maxHP);
 
         const float actualRatio =
             static_cast<float>(currentHP) / static_cast<float>(maxHP);
 
         constexpr int x = 16;
         constexpr int y = 16;
 
         constexpr int outerW = 120;
         constexpr int outerH = 14;
         constexpr int padding = 2;
 
         constexpr int innerW = outerW - padding * 2;
         constexpr int innerH = outerH - padding * 2;
 
         const int fillW = static_cast<int>(innerW * m_displayRatio);
         const int chipW = static_cast<int>(innerW * m_chipRatio);
 
         const bool lowHealth = actualRatio <= 0.25f;
         const bool criticalHealth = actualRatio <= 0.10f;
         
         float pulse = 0.0f;
         if (lowHealth && m_damageFlashTimer <= 0.0f)
         {
             pulse = 0.5f + 0.5f * std::sin(m_lowHealthPulseTimer * 10.5f);
         }
         
         const int pulseGrow = (lowHealth && pulse > 0.55f) ? 1 : 0;
         
         SDL_Rect outer{
             x,
             y - pulseGrow,
             outerW,
             outerH + pulseGrow * 2
         };
         
         SDL_Rect innerBg{
             outer.x + padding,
             outer.y + padding,
             innerW,
             outer.h - padding * 2
         };
         
         SDL_Rect chip{
             innerBg.x,
             innerBg.y,
             chipW,
             innerBg.h
         };
         
         SDL_Rect fill{
             innerBg.x,
             innerBg.y,
             fillW,
             innerBg.h
         };
 
         const SDL_Color shadowColor{0, 0, 0, 160};
         const SDL_Color borderColor{109, 90, 58, 255};
         const SDL_Color innerColor {20, 20, 20, 220};
         const SDL_Color chipColor  {220, 150, 70, 220};
 
         SDL_Color hpColor{198, 40, 40, 255};
 
         if (m_damageFlashTimer > 0.0f)
         {
             hpColor = SDL_Color{255, 235, 210, 255};
         }
         else if (lowHealth)
         {
             hpColor = SDL_Color{
                 static_cast<Uint8>(170 + 85 * pulse),
                 static_cast<Uint8>(18  + 55 * pulse),
                 static_cast<Uint8>(18  + 55 * pulse),
                 255
             };
         }
 
         SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
 
         SDL_Rect shadow = outer;
         shadow.x += 2;
         shadow.y += 2;
         
         SDL_Color activeShadow = shadowColor;
         if (lowHealth && m_damageFlashTimer <= 0.0f)
         {
             activeShadow.a = Alpha(150.0f + 80.0f * pulse);
         }
         
         SDL_SetRenderDrawColor(
             sdl,
             activeShadow.r,
             activeShadow.g,
             activeShadow.b,
             activeShadow.a
         );
         SDL_RenderFillRect(sdl, &shadow);
 
         SDL_SetRenderDrawColor(sdl, borderColor.r, borderColor.g, borderColor.b, borderColor.a);
         SDL_RenderFillRect(sdl, &outer);
 
         SDL_SetRenderDrawColor(sdl, innerColor.r, innerColor.g, innerColor.b, innerColor.a);
         SDL_RenderFillRect(sdl, &innerBg);
 
         SDL_SetRenderDrawColor(sdl, chipColor.r, chipColor.g, chipColor.b, chipColor.a);
         SDL_RenderFillRect(sdl, &chip);
 
         SDL_SetRenderDrawColor(sdl, hpColor.r, hpColor.g, hpColor.b, hpColor.a);
         SDL_RenderFillRect(sdl, &fill);
 
         const std::string hpText = "HP " + std::to_string(currentHP);
 
         SDL_Rect textBounds{
             outer.x + outer.w + 10,
             outer.y - 1,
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

         if (inventory)
        {
            const int totalPotions =
                inventory->lesserHealingPotions +
                inventory->healingPotions +
                inventory->greaterHealingPotions;

            const std::string itemText =
                "Gold " + std::to_string(inventory->gold) +
                "   Potions " + std::to_string(totalPotions);

            m_renderer->GetFontSystem().DrawText(
                "hud",
                itemText,
                outer.x,
                outer.y + outer.h + 8,
                SDL_Color{235, 214, 184, 255}
            );
        }
 
         SDL_SetRenderDrawColor(sdl, 0, 0, 0, 255);
         SDL_RenderDrawRect(sdl, &outer);
         
         // Critical health vignette: subtle red screen-edge warning under 10% HP.
         if (criticalHealth && m_damageFlashTimer <= 0.0f)
         {
             const Uint8 vignetteAlpha = Alpha(30.0f + 35.0f * pulse);
         
             SDL_SetRenderDrawColor(sdl, 120, 0, 0, vignetteAlpha);
         
             SDL_Rect topEdge{0, 0, 800, 18};
             SDL_Rect bottomEdge{0, 582, 800, 18};
             SDL_Rect leftEdge{0, 0, 18, 600};
             SDL_Rect rightEdge{782, 0, 18, 600};
         
             SDL_RenderFillRect(sdl, &topEdge);
             SDL_RenderFillRect(sdl, &bottomEdge);
             SDL_RenderFillRect(sdl, &leftEdge);
             SDL_RenderFillRect(sdl, &rightEdge);
         }
         
         SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_NONE);
     }
 }