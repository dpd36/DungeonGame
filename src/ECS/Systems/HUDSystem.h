#pragma once

/**
 * ============================================================================
 * @file HUDSystem.h
 * @brief Minimal gameplay HUD render system.
 *
 * OVERVIEW
 * --------
 * HUDSystem renders screen-space gameplay UI after the world has been drawn.
 * HUD v1 intentionally starts small and only displays the local player's health
 * bar in the top-left corner.
 *
 * RESPONSIBILITIES
 * ----------------
 *   - Find the local player entity.
 *   - Read HealthComponent.
 *   - Draw a screen-space health bar.
 *
 * NON-RESPONSIBILITIES
 * --------------------
 *   - Inventory rendering.
 *   - Stamina rendering.
 *   - Gold/currency rendering.
 *   - Menus or pause UI.
 *   - Gameplay logic.
 *
 * SYSTEM ORDER
 * ------------
 * HUDSystem should run in the render phase after RendererSystem so it appears
 * on top of the world.
 *
 * ============================================================================
 */

 #include "ECS/System.h"
 #include "ECS/EntityRegistry.h"
 #include "ECS/ComponentManager.h"
 
 #include "ECS/Components/HealthComponent.h"
 #include "ECS/Components/InventoryComponent.h"
 #include "ECS/Components/PlayerTag.h"
 
 #include "Engine/Rendering/Renderer.h"
 
 namespace ECS
 {
     class HUDSystem : public System
     {
     public:
         HUDSystem()
             : System(SystemPhase::Render)
         {
         }
 
         void SetRenderer(Engine::Renderer* renderer)
         {
             m_renderer = renderer;
         }
 
         void Update(EntityRegistry& registry,
                     ComponentManager& components,
                     float dt) override;
 
     private:
         void UpdateHealthAnimation(const HealthComponent& health, float dt);
         void DrawHealthBar(const HealthComponent& health,
                            const InventoryComponent* inventory) const; 
     private:
         Engine::Renderer* m_renderer = nullptr;
 
         int   m_lastHP = -1;
         float m_displayRatio = 1.0f;
         float m_chipRatio = 1.0f;
         float m_damageFlashTimer = 0.0f;
         float m_lowHealthPulseTimer = 0.0f;
     };
 }