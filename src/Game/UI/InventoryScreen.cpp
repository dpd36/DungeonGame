#include "InventoryScreen.h"

#include "Game/UI/UITextCache.h"
#include "ECS/Systems/UIInputSystem.h"
#include "ECS/Systems/RendererSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Rendering/SpriteSheetCache.h"
#include "Engine/Rendering/SpriteSheet.h"
#include "Game/System/SystemLoader/LoadSpriteData.h"
#include "Game/System/InventoryItemDisplayRegistry.h"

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

    int GetSlotCount(const InventoryViewData& data,
                     const Game::InventoryDisplaySlot& slot)
    {
        if (slot.type == Game::InventoryDisplaySlotType::Gold)
            return data.gold;

        if (!slot.hasPotionTier)
            return 0;

        switch (slot.potionTier)
        {
            case ECS::PotionTier::Lesser:
                return data.lesserHealingPotions;

            case ECS::PotionTier::Moderate:
                return data.healingPotions;

            case ECS::PotionTier::Greater:
                return data.greaterHealingPotions;
        }

        return 0;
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
    m_ignoreInitialInventoryKey = true;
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

    if (m_ignoreInitialInventoryKey)
    {
        if (!inputSystem->IsKeyHeld(SDL_SCANCODE_I))
            m_ignoreInitialInventoryKey = false;
    }

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_ESCAPE) ||
                                 (!m_ignoreInitialInventoryKey &&
                                 inputSystem->IsKeyPressed(SDL_SCANCODE_I)))
    {
        if (m_onClose)
            m_onClose();

        return;
    }

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_LEFT))
    {
        m_selectedPotionSlot--;
        const auto potionSlots = Game::InventoryItemDisplayRegistry::GetPotionSlots();
        const int maxPotionSlot = static_cast<int>(potionSlots.size()) - 1;
        
        if (maxPotionSlot < 0)
            return;
        
        if (m_selectedPotionSlot < 0)
            m_selectedPotionSlot = maxPotionSlot;
    
        return;
    }
    
    if (inputSystem->IsKeyPressed(SDL_SCANCODE_RIGHT))
    {
        m_selectedPotionSlot++;
        const auto potionSlots = Game::InventoryItemDisplayRegistry::GetPotionSlots();
        const int maxPotionSlot = static_cast<int>(potionSlots.size()) - 1;
        
        if (maxPotionSlot < 0)
            return;
        
        if (m_selectedPotionSlot > maxPotionSlot)
            m_selectedPotionSlot = 0;
    
        return;
    }

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_RETURN))
    {
        if (m_onUsePotion)
        {
            const auto potionSlots = Game::InventoryItemDisplayRegistry::GetPotionSlots();

            if (m_selectedPotionSlot >= 0 &&
                m_selectedPotionSlot < static_cast<int>(potionSlots.size()) &&
                potionSlots[m_selectedPotionSlot].hasPotionTier)
            {
                m_onUsePotion(potionSlots[m_selectedPotionSlot].potionTier);
            }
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
    
    const auto& slots = Game::InventoryItemDisplayRegistry::GetSlots();
    const auto potionSlots = Game::InventoryItemDisplayRegistry::GetPotionSlots();
    
    int drawnSlotIndex = 0;
    int potionSlotIndex = 0;
    
    for (const auto& displaySlot : slots)
    {
        SDL_Rect slot{
            slotsStartX + (slotSize + slotGap) * drawnSlotIndex,
            slotsY,
            slotSize,
            slotSize
        };
    
        const bool isPotion =
            displaySlot.type == Game::InventoryDisplaySlotType::Potion;
    
        const bool selected =
            isPotion && potionSlotIndex == m_selectedPotionSlot;
    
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
    
        DrawIcon(
            rendererSystem,
            displaySlot.entityId,
            "idle",
            SDL_Rect{slot.x + 12, slot.y + 8, 32, 32}
        );
    
        const int count = GetSlotCount(data, displaySlot);
    
        rendererSystem->DrawTextCentered(
            "hud",
            (isPotion ? "x" : "") + std::to_string(count),
            SDL_Rect{slot.x, slot.y + 38, slot.w, 20},
            selected ? selectedBorder : textColor
        );
    
        rendererSystem->DrawTextCentered(
            "hud",
            displaySlot.label,
            SDL_Rect{slot.x - 12, slot.y + 62, slot.w + 24, 22},
            selected ? selectedBorder : mutedColor
        );
    
        if (isPotion)
            potionSlotIndex++;
    
        drawnSlotIndex++;
    }
    
    rendererSystem->DrawTextCentered(
        "hud",
        "LEFT/RIGHT: Select   ENTER: Use   I/ESC: Close",
        SDL_Rect{panel.x, panel.y + 310, panel.w, 28},
        mutedColor
    );
}