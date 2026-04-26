/**
 * ============================================================================
 * @file UIManager.cpp
 * @brief Runtime UI stack manager for the DungeonGame engine.
 *
 * OVERVIEW
 * --------
 * UIManager owns the runtime UI stack:
 *   • Push / pop UIScreens
 *   • Modal vs non-modal behavior
 *   • Input routing (SDL → UIInputSystem → UIScreen)
 *   • Update propagation (top-down until modal)
 *   • Render layering (bottom → top)
 *   • ESC dismissal rules
 *
 * UIManager is a GAME-LEVEL system, not an ECS system.
 * It is driven explicitly by GameControlLoop.
 *
 * FONT + TEXT SYSTEM INTEGRATION (NEW)
 * ------------------------------------
 * - RendererSystem owns FontSystem.
 * - UITextCache depends on FontSystem for text rendering.
 * - UITextCache must be initialized BEFORE any UIScreen renders text.
 * - UIManager now auto-initializes UITextCache when RendererSystem is injected.
 *
 * This preserves all architectural invariants:
 *   • SystemLoader loads fonts (file I/O)
 *   • RendererSystem owns FontSystem
 *   • UIManager wires UI runtime systems
 *   • UIScreens never perform file I/O
 *
 * ============================================================================
 */

#include "Game/UI/UIManager.h"
#include "Game/UI/UITextCache.h"            //  for auto-init
#include "ECS/Systems/UIMouseInput.h"
#include "Engine/Rendering/Renderer.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <SDL.h>

namespace Game
{
    // ============================================================================
    //  Destructor
    // ============================================================================
    UIManager::~UIManager()
    {
        for (auto& screen : screenStack)
            screen->OnExit();

        screenStack.clear();
        DebugOverlay::Get().LogInfo("UIManager", "UIManager destroyed");
    }

    // ============================================================================
    //  Dependency Injection
    // ============================================================================
    void UIManager::SetInputSystem(ECS::UIInputSystem* inputSystem)
    {
        this->inputSystem = inputSystem;
        if (inputSystem)
            DebugOverlay::Get().LogInfo("UIManager", "InputSystem injected");
    }

    void UIManager::SetMouseInput(ECS::UIMouseInput* mouseInput)
    {
        this->mouseInput = mouseInput;
        if (mouseInput)
            DebugOverlay::Get().LogInfo("UIManager", "UIMouseInput injected");
    }

    void UIManager::SetRendererSystem(Game::RendererSystem* rendererSys)
    {
        rendererSystem = rendererSys;

        if (rendererSys)
        {
            DebugOverlay::Get().LogInfo("UIManager", "RendererSystem injected");

            // --------------------------------------------------------------------
            //  UITextCache Auto‑Initialization (NEW)
            // --------------------------------------------------------------------
            //  UI text rendering depends on:
            //      • RendererSystem (for texture creation)
            //      • FontSystem     (owned by RendererSystem)
            //
            //  UITextCache must be initialized BEFORE any UIScreen attempts to
            //  render text. By initializing here, we guarantee:
            //
            //      • GameControlLoop does NOT need to know about UITextCache
            //      • SystemLoader loads fonts → RendererSystem owns FontSystem
            //      • UIManager wires RendererSystem → UITextCache becomes ready
            //      • UIScreens can safely call GetTexture() immediately
            //
            //  This preserves all architectural invariants:
            //      - No gameplay subsystem performs file I/O
            //      - UIManager owns UI runtime behavior
            //      - SystemLoader owns asset loading
            //      - RendererSystem owns FontSystem
            // --------------------------------------------------------------------
            UITextCache::Get().Init(rendererSys);

            DebugOverlay::Get().LogInfo("UIManager",
                "UITextCache initialized with RendererSystem");
        }
    }

    // ============================================================================
    //  PushScreen
    // ============================================================================
    void UIManager::PushScreen(std::shared_ptr<UIScreen> screen)
    {
        if (!screen)
            return;

        screen->OnEnter();
        screenStack.push_back(screen);

        DebugOverlay::Get().LogInfo("UIManager",
            "Screen pushed. Stack size: " + std::to_string(screenStack.size()));
    }

    // ============================================================================
    //  PopScreen
    // ============================================================================
    void UIManager::PopScreen()
    {
        if (screenStack.empty())
            return;

        screenStack.back()->OnExit();
        screenStack.pop_back();

        DebugOverlay::Get().LogInfo("UIManager",
            "Screen popped. Stack size: " + std::to_string(screenStack.size()));
    }

    // ============================================================================
    //  ClearScreens
    // ============================================================================
    void UIManager::ClearScreens()
    {
        while (!screenStack.empty())
        {
            screenStack.back()->OnExit();
            screenStack.pop_back();
        }

        DebugOverlay::Get().LogInfo("UIManager", "All UI screens cleared");
    }

    // ============================================================================
    //  HandleEvent
    // ============================================================================
    bool UIManager::HandleEvent(const SDL_Event& e)
    {
        if (screenStack.empty())
            return false;

        auto top = screenStack.back();

        // ------------------------------------------------------------
        // ESC dismissal logic
        // ------------------------------------------------------------
        if (e.type == SDL_KEYDOWN &&
            e.key.repeat == 0 &&
            e.key.keysym.sym == SDLK_ESCAPE)
        {
            if (top->IsEscDismissible())
            {
                PopScreen();
                return true; // ESC was consumed by UI
            }

            return true; // ESC is blocked by modal or non-dismissable screen
        }

        // ------------------------------------------------------------
        // Forward all other events to the top screen
        // ------------------------------------------------------------
        const bool consumed = top->OnEvent(e);

        // UI always consumes events while active.
        return true;
    }

    // ============================================================================
    //  Update
    // ============================================================================
    void UIManager::Update(float dt)
    {
        if (screenStack.empty())
            return;

        // Copy shared_ptr to keep screen alive if callbacks pop screens.
        auto top = screenStack.back();

        // Top screen always receives input + update.
        top->OnUpdate(dt);
        if (inputSystem)
            top->OnInput(inputSystem);
        if (mouseInput)
            top->OnMouseInput(mouseInput);

        // Modal screens block update propagation.
        if (top->IsModal())
            return;

        // Non-modal: propagate update downward until a modal is encountered.
        for (int i = static_cast<int>(screenStack.size()) - 2; i >= 0; --i)
        {
            auto& s = screenStack[i];
            s->OnUpdate(dt);

            if (s->IsModal())
                break;
        }
    }

    // ============================================================================
    //  Render
    // ============================================================================
    void UIManager::Render() const
    {
        if (screenStack.empty() || !rendererSystem)
            return;

        // Render bottom → top
        for (const auto& screen : screenStack)
            screen->OnRender(rendererSystem);
    }

    // ============================================================================
    //  RenderOverlay
    // ============================================================================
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

    // ============================================================================
    //  HasActiveScreen
    // ============================================================================
    bool UIManager::HasActiveScreen() const
    {
        return !screenStack.empty();
    }
}
