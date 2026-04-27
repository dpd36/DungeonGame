#pragma once
#include <vector>
#include <memory>

#include "Game/UI/UIScreen.h"
#include "ECS/Systems/InputSystem.h"        // Input routing (not owned)
#include "ECS/Systems/RendererSystem.h"     // Game-level renderer (legacy location)
#include "Engine/Rendering/Renderer.h"      // Low-level SDL wrapper

namespace ECS { class UIMouseInput; }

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
    //  - Manage UI screen stack (push/pop/clear)
    //  - Drive UIScreen lifecycle (OnEnter/OnExit/OnUpdate/OnInput/OnRender)
    //  - Handle ESC key according to screen rules (IsEscDismissible)
    //  - Support modal vs non-modal screens (IsModal)
    //  - Render a dark transparent overlay behind UI
    //
    //  Only the top screen receives input. Updates propagate downward until
    //  a modal screen is encountered. Rendering is bottom → top.
    //
    //  TEXT SYSTEM INTEGRATION (NEW)
    //  -----------------------------
    //  - RendererSystem owns FontSystem.
    //  - UITextCache depends on FontSystem for text rendering.
    //  - UITextCache must be initialized BEFORE any UIScreen renders text.
    //  - UIManager now auto-initializes UITextCache inside SetRendererSystem().
    //
    //  This preserves all architectural invariants:
    //      • SystemLoader loads fonts (file I/O)
    //      • RendererSystem owns FontSystem
    //      • UIManager wires UI runtime systems
    //      • UIScreens never perform file I/O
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
        //
        // SetRendererSystem:
        //   - Injects RendererSystem.
        //   - Automatically initializes UITextCache with RendererSystem.
        //   - Ensures UIScreens can safely render text immediately.
        void SetInputSystem(ECS::UIInputSystem* inputSystem);
        void SetRendererSystem(Game::RendererSystem* rendererSys);
        void SetMouseInput(ECS::UIMouseInput* mouseInput);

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
        // ClearScreens:
        //   - Calls OnExit() on all screens and empties the stack.
        //
        // HasActiveScreen:
        //   - Returns true if any UI screen is active.
        void PushScreen(std::shared_ptr<UIScreen> screen);
        void PopScreen();
        void ClearScreens();
        bool HasActiveScreen() const;

        // ---------------------------------------------------------------------
        // Update
        // ---------------------------------------------------------------------
        // Drives the UI stack once per frame:
        //   - Top screen:
        //       • OnUpdate(dt)
        //       • OnInput(inputSystem) (if injected)
        //   - Non-modal screens below:
        //       • OnUpdate(dt) (propagated downward until a modal is hit)
        //
        // Input is only delivered to the top screen. Modal screens block
        // update propagation to screens below.
        void Update(float dt);

        // ---------------------------------------------------------------------
        // Render
        // ---------------------------------------------------------------------
        // Renders all UIScreens via RendererSystem, bottom → top.
        //
        // Called from GameControlLoop::Render(), after RenderOverlay().
        void Render() const;

        // ---------------------------------------------------------------------
        // HandleEvent
        // ---------------------------------------------------------------------
        // Processes SDL events before gameplay input.
        //
        // Behavior:
        //   - If no screens are active: returns false.
        //   - ESC:
        //       • If top screen IsEscDismissible() → PopScreen() and return true.
        //       • Otherwise → return true (ESC is blocked by UI).
        //   - All other events:
        //       • Forwarded to top->OnEvent(e).
        //       • UIManager currently always returns true while UI is active.
        //
        // Hybrid UI/gameplay input can be added later by changing this contract.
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
        // Called by GameControlLoop before UIManager::Render().
        void RenderOverlay(Engine::Renderer* renderer,
                           int screenWidth,
                           int screenHeight) const;

    private:
        // Stack of active UI screens (top = active)
        std::vector<std::shared_ptr<UIScreen>> screenStack;

        // Injected dependencies (not owned)
        ECS::UIInputSystem*   inputSystem    = nullptr;
        ECS::UIMouseInput*    mouseInput     = nullptr;
        Game::RendererSystem* rendererSystem = nullptr;
    };
}
