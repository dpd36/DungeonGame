#pragma once

#include "Game/UI/UIScreen.h"
#include "ECS/Components/PotionUseRequestComponent.h"

#include <functional>
#include <string>

/**
 * ============================================================================
 * @file InventoryScreen.h
 * @brief Modal inventory UI screen.
 *
 * InventoryScreen renders the player's inventory overlay. V1 is display-only
 * and uses the existing UIScreen/UIManager stack.
 * ============================================================================
 */

struct InventoryViewData
{
    int gold = 0;
    int lesserHealingPotions = 0;
    int healingPotions = 0;
    int greaterHealingPotions = 0;
};

class InventoryScreen : public UIScreen
{
public:
    InventoryScreen();
    ~InventoryScreen() override;

    bool IsEscDismissible() const override { return true; }
    bool IsModal() const override { return true; }

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dt) override;
    void OnInput(ECS::UIInputSystem* inputSystem) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;

    std::function<void()> m_onClose;
    std::function<InventoryViewData()> m_getInventoryData;
    std::function<void(ECS::PotionTier)> m_onUsePotion;


private:
    int m_selectedPotionSlot = 0;
    bool m_ignoreInitialInventoryKey = true;
};