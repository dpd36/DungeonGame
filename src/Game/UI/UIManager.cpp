#include "Game/UI/UIManager.h"
#include "Engine/Rendering/Renderer.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <SDL.h>

namespace Game
{
    // ========================================================================
    //  UIManager Destructor
    // ------------------------------------------------------------------------
    //  Ensures all active screens receive OnExit() before shutdown.
    //  This prevents dangling UI state, unflushed transitions, and
    //  incomplete teardown of UI resources.
    // ========================================================================
    UIManager::~UIManager()
    {
        for (auto& screen : screenStack)
            screen->OnExit();

        screenStack.clear();
        DebugOverlay::Get().LogInfo("UIManager", "UIManager destroyed");
    }

    // ========================================================================
    //  Dependency Injection: InputSystem
    // ------------------------------------------------------------------------
    //  UIManager does NOT own the InputSystem. It only receives a pointer
    //  so it can route UI input to the active UIScreen.
    //
    //  Architectural Note:
    //  - InputSystem remains the single source of truth for SDL input.
    //  - UIManager only consumes input; it never polls SDL directly.
    // ========================================================================
    void UIManager::SetInputSystem(ECS::UIInputSystem* inputSystem)
    {
        this->inputSystem = inputSystem;
        if (this->inputSystem)
            DebugOverlay::Get().LogInfo("UIManager", "InputSystem injected");
    }

    // ========================================================================
    //  Dependency Injection: RendererSystem
    // ------------------------------------------------------------------------
    //  RendererSystem is a GAME-LEVEL rendering orchestrator (not ECS),
    //  historically located in ECS/Systems but living in the Game namespace.
    //
    //  UIManager uses RendererSystem to render UI screens, while the
    //  overlay uses Engine::Renderer directly for low-level SDL calls.
    //
    //  Architectural Note:
    //  - RendererSystem is not moved during this sprint.
    //  - UIManager must treat it as a game-level dependency.
    // ========================================================================
    void UIManager::SetRendererSystem(Game::RendererSystem* rendererSys)
    {
        rendererSystem = rendererSys;
        if (rendererSystem)
            DebugOverlay::Get().LogInfo("UIManager", "RendererSystem injected");
    }

    // ========================================================================
    //  PushScreen
    // ------------------------------------------------------------------------
    //  Adds a new UIScreen to the top of the stack.
    //  Calls OnEnter() so the screen can initialize its state.
    //
    //  Example use cases:
    //  - Pause menu
    //  - Inventory screen
    //  - Dialogue window
    //  - Settings menu
    //
    //  Only the top screen receives input, update, and render calls.
    // ========================================================================
    void UIManager::PushScreen(std::shared_ptr<UIScreen> screen)
    {
        if (!screen)
            return;

        screen->OnEnter();
        screenStack.push_back(screen);

        DebugOverlay::Get().LogInfo("UIManager",
            "Screen pushed. Stack size: " + std::to_string(screenStack.size()));
    }

    // ========================================================================
    //  PopScreen
    // ------------------------------------------------------------------------
    //  Removes the top UIScreen from the stack.
    //  Calls OnExit() so the screen can clean up its state.
    //
    //  If the stack becomes empty, UI mode ends automatically.
    // ========================================================================
    void UIManager::PopScreen()
    {
        if (screenStack.empty())
            return;

        screenStack.back()->OnExit();
        screenStack.pop_back();

        DebugOverlay::Get().LogInfo("UIManager",
            "Screen popped. Stack size: " + std::to_string(screenStack.size()));
    }

        void UIManager::ClearScreens()
    {
        // We pop from the top until nothing is left.
        // This gives every screen a chance to clean itself up.
        while (!screenStack.empty())
        {
            screenStack.back()->OnExit();
            screenStack.pop_back();
        }

        DebugOverlay::Get().LogInfo("UIManager", "All UI screens cleared");
    }

    // ========================================================================
    //  HandleEvent
    // ------------------------------------------------------------------------
    //  Handles SDL events BEFORE they reach the game.
    //
    //  Current behavior:
    //  - ESC closes the top screen.
    //  - Returns true if the UI consumed the event.
    //
    //  Architectural Note:
    //  - This is Eli’s ESC behavior merged into Jayden’s UI system.
    //  - GameControlLoop should check this BEFORE gameplay input.
    // ========================================================================
    bool UIManager::HandleEvent(const SDL_Event& e)
    {
        if (e.type == SDL_KEYDOWN &&
            e.key.repeat == 0 &&
            e.key.keysym.sym == SDLK_ESCAPE)
        {
            // Only pop if the top screen allows ESC dismissal.
            if (!screenStack.empty() && screenStack.back()->IsEscDismissible())
                PopScreen();

            // Always consume the event while any UI screen is active.
            return !screenStack.empty();
        }

        // Forward all other events to the top screen only.
        if (!screenStack.empty())
        {
            screenStack.back()->OnEvent(e);
            return true; // UI is active; consume the event
        }

        return false;
    }

    // ========================================================================
    //  Update
    // ------------------------------------------------------------------------
    //  Drives the active UIScreen:
    //  - OnUpdate(dt)
    //  - OnInput(inputSystem)
    //  - OnRender(rendererSystem)
    //
    //  Only the top screen is updated.
    //
    //  Architectural Note:
    //  - UIManager is NOT an ECS system.
    //  - GameControlLoop calls UIManager::Update() after world rendering.
    // ========================================================================
    void UIManager::Update(float dt)
    {
        if (screenStack.empty())
            return;

        // Input always goes only to the top screen.
        // Copy the shared_ptr so the screen stays alive even if OnInput()
        // triggers a callback that calls PopScreen() mid-update.
        auto top = screenStack.back();
        top->OnUpdate(dt);
        if (inputSystem)
            top->OnInput(inputSystem);

        if (top->IsModal())
            return; // modal screen: block update propagation to screens below

        // Non-modal top: propagate OnUpdate() downward until a modal screen.
        // Input is NOT propagated — only the top screen receives input.
        for (int i = static_cast<int>(screenStack.size()) - 2; i >= 0; --i)
        {
            screenStack[i]->OnUpdate(dt);
            if (screenStack[i]->IsModal())
                break;
        }
    }

    void UIManager::Render() const
    {
        if (screenStack.empty() || !rendererSystem)
            return;

        // Render all screens bottom-to-top so overlays and dialogs appear
        // correctly on top of the screens below them.
        for (const auto& screen : screenStack)
            screen->OnRender(rendererSystem);
    }

    // ========================================================================
    //  RenderOverlay
    // ------------------------------------------------------------------------
    //  Draws a dark transparent fullscreen overlay.
    //
    //  Purpose:
    //  - Indicates the game is in UI mode.
    //  - Dim the world behind menus.
    //
    //  Uses Engine::Renderer directly because:
    //  - Overlay is a low-level SDL draw
    //  - RendererSystem handles world + UI screen rendering
    //  - Overlay must be drawn AFTER world render but BEFORE UI screens
    //
    //  This is Eli’s overlay logic merged into the unified UI system.
    // ========================================================================
    void UIManager::RenderOverlay(Engine::Renderer* renderer,
                                  int screenWidth,
                                  int screenHeight) const
    {
        if (!renderer)
            return;

        SDL_Renderer* sdl = renderer->GetSDLRenderer();
        if (!sdl)
            return;

        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(sdl, 0, 0, 0, 128);

        SDL_Rect fullScreenRect{ 0, 0, screenWidth, screenHeight };
        SDL_RenderFillRect(sdl, &fullScreenRect);
    }
}
