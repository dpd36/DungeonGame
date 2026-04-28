#include "InventoryScreen.h"

#include "Game/UI/UITextCache.h"
#include "ECS/Systems/UIInputSystem.h"
#include "ECS/Systems/RendererSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Rendering/SpriteSheetCache.h"
#include "Engine/Rendering/SpriteSheet.h"
#include "Game/System/SystemLoader/LoadSpriteData.h"

#include <string>
#include <SDL.h>

/**
 * ============================================================================
 * @file InventoryScreen.cpp
 * @brief Renders the inventory overlay.
 * ============================================================================
 */

 namespace
 {
     void DrawIcon(Game::RendererSystem* rendererSystem,
                   int entityId,
                   const std::string& animName,
                   const SDL_Rect& dst)
     {
         const auto& sheetMap = Game::GetSheetsForEntity(entityId);
 
         auto it = sheetMap.find(animName);
         if (it == sheetMap.end())
             return;
 
         const Game::SpriteSheet* sheet =
             Game::SpriteSheetCache::Get(it->second);
 
         if (!sheet || !sheet->texture || sheet->frames.empty())
             return;
 
         const int frameIndex = sheet->frames[0];
 
         int texW = 0;
         int texH = 0;
         SDL_QueryTexture(sheet->texture, nullptr, nullptr, &texW, &texH);
 
         const int columns = texW / sheet->frameWidth;
 
         SDL_Rect src{
             (frameIndex % columns) * sheet->frameWidth,
             (frameIndex / columns) * sheet->frameHeight,
             sheet->frameWidth,
             sheet->frameHeight
         };
 
         rendererSystem->DrawTexture(sheet->texture, &src, dst);
     }
 }

InventoryScreen::InventoryScreen()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen created");
}

InventoryScreen::~InventoryScreen()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen destroyed");
}

void InventoryScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen entered");
}

void InventoryScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen exiting");
}

void InventoryScreen::OnUpdate(float /*dt*/)
{
}

void InventoryScreen::OnInput(ECS::UIInputSystem* inputSystem)
{
    if (!inputSystem)
        return;

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_ESCAPE))
    {
        if (m_onClose)
            m_onClose();
    
        return;
    }

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_LEFT))
    {
        m_selectedPotionSlot--;
        if (m_selectedPotionSlot < 0)
            m_selectedPotionSlot = 2;
    
        return;
    }
    
    if (inputSystem->IsKeyPressed(SDL_SCANCODE_RIGHT))
    {
        m_selectedPotionSlot++;
        if (m_selectedPotionSlot > 2)
            m_selectedPotionSlot = 0;
    
        return;
    }

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_RETURN))
    {
        if (m_onUsePotion)
        {
            ECS::PotionTier tier = ECS::PotionTier::Lesser;

            if (m_selectedPotionSlot == 1)
                tier = ECS::PotionTier::Moderate;
            else if (m_selectedPotionSlot == 2)
                tier = ECS::PotionTier::Greater;

            m_onUsePotion(tier);
        }

        return;
    }

    UIScreen::OnInput(inputSystem);
}

void InventoryScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    if (!rendererSystem)
        return;

    int screenW = 0;
    int screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    SDL_Rect panel{
        screenW / 2 - 220,
        screenH / 2 - 180,
        440,
        360
    };

    rendererSystem->DrawFilledRect(
        panel,
        SDL_Color{18, 16, 14, 235}
    );

    rendererSystem->DrawRect(
        panel,
        SDL_Color{120, 96, 58, 255}
    );

    SDL_Color titleColor{235, 214, 184, 255};

    SDL_Texture* titleTex = UITextCache::Get().GetTexture(
        "inventory_title",
        "title",
        "Inventory",
        titleColor
    );

    rendererSystem->DrawTextureCentered(
        titleTex,
        SDL_Rect{panel.x, panel.y + 20, panel.w, 70}
    );

    SDL_Color textColor{220, 205, 180, 255};

    InventoryViewData data{};

    if (m_getInventoryData)
        data = m_getInventoryData();

    constexpr int slotSize = 56;
    constexpr int slotGap  = 18;
    
    const int totalSlotsW = slotSize * 4 + slotGap * 3;
    const int slotsStartX = panel.x + (panel.w - totalSlotsW) / 2;
    const int slotsY = panel.y + 145;
    
    const SDL_Color slotColor{38, 34, 30, 240};
    const SDL_Color slotBorder{110, 90, 58, 255};
    const SDL_Color selectedBorder{255, 230, 170, 255};
    const SDL_Color mutedColor{160, 145, 120, 255};
    
    // Gold display slot.
    SDL_Rect goldSlot{slotsStartX, slotsY, slotSize, slotSize};
    rendererSystem->DrawFilledRect(goldSlot, slotColor);
    rendererSystem->DrawRect(goldSlot, slotBorder);
    
    DrawIcon(rendererSystem, 2010000, "idle", SDL_Rect{goldSlot.x + 12, goldSlot.y + 8, 32, 32});
    
    rendererSystem->DrawTextCentered(
        "hud",
        std::to_string(data.gold),
        SDL_Rect{goldSlot.x, goldSlot.y + 38, goldSlot.w, 20},
        textColor
    );
    
    // Potion slots.
    struct PotionSlot
    {
        const char* label;
        int count;
    };
    
    PotionSlot potions[3] = {
        {"Lesser",   data.lesserHealingPotions},
        {"Moderate", data.healingPotions},
        {"Greater",  data.greaterHealingPotions}
    };
    
    for (int i = 0; i < 3; ++i)
    {
        SDL_Rect slot{
            slotsStartX + (slotSize + slotGap) * (i + 1),
            slotsY,
            slotSize,
            slotSize
        };
    
        const bool selected = i == m_selectedPotionSlot;
    
        rendererSystem->DrawFilledRect(slot, slotColor);
        rendererSystem->DrawRect(slot, selected ? selectedBorder : slotBorder);
    
        if (selected)
        {
            SDL_Rect outerHighlight{
                slot.x - 2,
                slot.y - 2,
                slot.w + 4,
                slot.h + 4
            };
    
            rendererSystem->DrawRect(outerHighlight, selectedBorder);
        }
    
        int potionEntityId = 2010001;

        if (i == 1)
            potionEntityId = 2010002;
        else if (i == 2)
            potionEntityId = 2010003;

        DrawIcon(
            rendererSystem,
            potionEntityId,
            "idle",
            SDL_Rect{slot.x + 12, slot.y + 8, 32, 32}
        );
    
        rendererSystem->DrawTextCentered(
            "hud",
            "x" + std::to_string(potions[i].count),
            SDL_Rect{slot.x, slot.y + 38, slot.w, 20},
            selected ? selectedBorder : textColor
        );
    
        rendererSystem->DrawTextCentered(
            "hud",
            potions[i].label,
            SDL_Rect{slot.x - 12, slot.y + 62, slot.w + 24, 22},
            selected ? selectedBorder : mutedColor
        );
    }
    
    rendererSystem->DrawTextCentered(
        "hud",
        "LEFT/RIGHT: Select   ENTER: Use   ESC: Close",
        SDL_Rect{panel.x, panel.y + 310, panel.w, 28},
        mutedColor
    );
}