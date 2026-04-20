#pragma once
#include <vector>
#include <memory>

#include "Game/UI/UIScreen.h"
#include "ECS/Systems/InputSystem.h"        // Input routing (not owned)
#include "ECS/Systems/RendererSystem.h"     // Game-level renderer (legacy location)
#include "Engine/Rendering/Renderer.h"      // Low-level SDL wrapper

namespace Game
{
    // =========================================================================
    //  UIManager
    // -------------------------------------------------------------------------
    //  Central controller for all in-game UI. Manages a stack of UIScreens,
    //  routes input to the active screen, drives UI updates, and handles UI
    //  rendering through RendererSystem.
    //
    //  Architectural Notes:
    //  - UIManager is NOT an ECS system.
    //  - Lives in Game/UI (correct layer for game-specific UI).
    //  - GameControlLoop owns and updates UIManager.
    //  - RendererSystem is a game-level renderer (despite its folder path).
    //  - Engine::Renderer is used only for low-level overlay drawing.
    //
    //  Responsibilities:
    //  - Manage UI screen stack (push/pop)
    //  - Drive UIScreen lifecycle (OnEnter/OnExit/OnUpdate/OnInput/OnRender)
    //  - Handle ESC key to close screens
    //  - Render a dark transparent overlay behind UI
    //
    //  Only the top screen is active at any time.
    // =========================================================================
    class UIManager
    {
    public:
        UIManager() = default;
        ~UIManager();

        // ---------------------------------------------------------------------
        // Dependency Injection
        // ---------------------------------------------------------------------
        // UIManager does not own these systems. They are injected by
        // GameControlLoop and must remain valid for the lifetime of UIManager.
        void SetInputSystem(ECS::UIInputSystem* UIInputSystem);
        void SetRendererSystem(Game::RendererSystem* rendererSys);

        // ---------------------------------------------------------------------
        // Screen Stack Management
        // ---------------------------------------------------------------------
        // PushScreen:
        //   - Adds a new UIScreen to the top of the stack.
        //   - Calls OnEnter() immediately.
        //
        // PopScreen:
        //   - Removes the top UIScreen.
        //   - Calls OnExit() before removal.
        //
        // HasActiveScreen:
        //   - Returns true if any UI screen is active.
        void PushScreen(std::shared_ptr<UIScreen> screen);
        void PopScreen();
        bool HasActiveScreen() const { return !screenStack.empty(); }
        
        // Removes every screen from the stack in a safe order.
        // This helps ClearWorld() leave UI mode clean with no old menus left behind.
        void ClearScreens();

        // ---------------------------------------------------------------------
        // Update
        // ---------------------------------------------------------------------
        // Drives the active UIScreen:
        //   - OnUpdate(dt)
        //   - OnInput(inputSystem)
        //   - OnRender(rendererSystem)
        //
        // Called once per frame by GameControlLoop.
        void Update(float dt);

        // Renders the active UIScreen via RendererSystem.
        // Must be called from GameControlLoop::Render(), after RenderOverlay().
        void Render() const;

        // ---------------------------------------------------------------------
        // HandleEvent
        // ---------------------------------------------------------------------
        // Processes SDL events before gameplay input.
        //
        // Current behavior:
        //   - ESC closes the top screen.
        //   - Returns true if UI consumed the event.
        bool HandleEvent(const SDL_Event& e);

        // ---------------------------------------------------------------------
        // RenderOverlay
        // ---------------------------------------------------------------------
        // Draws a dark transparent fullscreen overlay behind UI screens.
        //
        // Uses Engine::Renderer directly because:
        //   - Overlay is a low-level SDL draw
        //   - RendererSystem handles world + UI screen rendering
        //
        // Called by GameControlLoop before UIManager::Update().
        void RenderOverlay(Engine::Renderer* renderer,
                           int screenWidth,
                           int screenHeight) const;

    private:
        // Stack of active UI screens (top = active)
        std::vector<std::shared_ptr<UIScreen>> screenStack;

        // Injected dependencies (not owned)
        ECS::UIInputSystem* inputSystem = nullptr;
        Game::RendererSystem* rendererSystem = nullptr;
    };
}
