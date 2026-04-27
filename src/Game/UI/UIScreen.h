#ifndef UIScreen_h
#define UIScreen_h

#include <memory>
#include <vector>

// Forward declarations to avoid heavy includes.
union SDL_Event;   // Defined in SDL2/SDL.h — forward-declared to avoid pulling in SDL here.

// UIScreen interacts with these systems but does not own them.
namespace Game
{
    class RendererSystem;   // Game-level renderer (not ECS)
}

namespace ECS
{
    class UIInputSystem;    // Input routing (not owned)
    class UIMouseInput;     // Mouse state (not owned)
}

class UIButton;

// ============================================================================
//  UIScreen
// ----------------------------------------------------------------------------
//  Abstract base class for all UI screens in the game.
//
//  A UIScreen represents a single UI layer such as:
//    - Pause menu
//    - Inventory screen
//    - Dialogue window
//    - Settings menu
//    - HUD overlays (if implemented as screens)
//
//  UIManager maintains a stack of UIScreens. Only the top screen is active.
//  UIScreen defines the lifecycle and behavior that UIManager drives:
//
//    OnEnter()   - Called when the screen becomes active.
//    OnExit()    - Called when the screen is removed.
//    OnUpdate()  - Per-frame logic.
//    OnInput()   - Input handling via InputSystem.
//    OnRender()  - Rendering via RendererSystem.
//
//  Architectural Notes:
//  - UIScreen is GAME-LEVEL UI, not engine-level.
//  - UIScreen does NOT know about SDL directly.
//  - UIScreen does NOT own InputSystem or RendererSystem.
//  - UIScreen is intentionally minimal; concrete screens implement behavior.
//
//  ---------------------------------------------------------------------------
//  Button Navigation Support (Optional)
//  ---------------------------------------------------------------------------
//  UIScreen now includes optional support for menu-style button navigation.
//  Screens that want to use buttons simply push UIButton instances into
//  m_buttons via AddButton(). UIScreen automatically handles:
//
//    - Up/Down navigation
//    - Enter activation
//    - Rendering all buttons
//
//  Screens that do not use buttons can ignore this entirely.
// ============================================================================
class UIScreen
{
protected:
    UIScreen() = default;

public:
    virtual ~UIScreen() = default;

    // ------------------------------------------------------------------------
    // Modal Behavior
    // ------------------------------------------------------------------------
    // IsModal:
    //   Returns true if this screen blocks OnUpdate() from propagating to
    //   screens below it in the stack. Default: true.
    //
    //   Override to false for non-modal overlays (e.g. HUD tooltips, floating
    //   panels) that allow underlying screens to keep updating.
    //
    // IsEscDismissible:
    //   Returns true if pressing ESC should pop this screen. Default: true.
    //
    //   Override to false for screens that must not be skipped with ESC
    //   (e.g. main menu, confirmation dialogs requiring explicit choice).
    virtual bool IsModal() const { return true; }
    virtual bool IsEscDismissible() const { return true; }

    // ------------------------------------------------------------------------
    // Lifecycle: Enter
    // ------------------------------------------------------------------------
    // Called when the screen is pushed onto the UIManager stack.
    // Use this to initialize UI state, load resources, or reset timers.
    virtual void OnEnter() {}

    // ------------------------------------------------------------------------
    // Lifecycle: Exit
    // ------------------------------------------------------------------------
    // Called when the screen is popped from the UIManager stack.
    // Use this to clean up UI state or release temporary resources.
    virtual void OnExit() {}

    // ------------------------------------------------------------------------
    // Update
    // ------------------------------------------------------------------------
    // Pure virtual: every screen must implement its update logic.
    //
    // dT = delta time in seconds.
    //
    // Typical uses:
    // - Animating UI elements
    // - Updating timers
    // - Driving transitions
    virtual void OnUpdate(float dT) = 0;

    // ------------------------------------------------------------------------
    // Event Handling
    // ------------------------------------------------------------------------
    // Called once per SDL event routed from UIManager::HandleEvent().
    // Receives raw SDL events (keydown, keyup, mouse, controller, text, etc.).
    //
    // Default implementation does nothing.
    // Override this to handle event-driven input (e.g. text input, mouse clicks).
    virtual bool OnEvent(const SDL_Event& e) { return false; }

    // ------------------------------------------------------------------------
    // Input Handling
    // ------------------------------------------------------------------------
    // Called once per frame with the injected InputSystem.
    //
    // Default implementation handles button navigation if buttons exist.
    // Override this to add screen-specific input behavior.
    virtual void OnInput(ECS::UIInputSystem* inputSystem);

    // ------------------------------------------------------------------------
    // Mouse Input Handling
    // ------------------------------------------------------------------------
    // Called once per frame with the current mouse state.
    //
    // Default implementation: hovers the button under the cursor (updating
    // m_selectedButton) and activates the button on left-click.
    // Override to add screen-specific mouse behavior.
    virtual void OnMouseInput(ECS::UIMouseInput* mouse);

    // ------------------------------------------------------------------------
    // Rendering
    // ------------------------------------------------------------------------
    // Pure virtual: every screen must implement its rendering logic.
    //
    // RendererSystem is the game-level renderer that wraps Engine::Renderer.
    // Screens should use RendererSystem to draw UI elements.
    virtual void OnRender(Game::RendererSystem* rendererSystem) = 0;

protected:
    // ======================================================================
    // Button Navigation Support (Optional)
    // ======================================================================
    //
    // Screens that want button navigation simply call AddButton().
    // UIScreen handles:
    //   - Up/Down navigation
    //   - Enter activation
    //   - Rendering all buttons
    //
    // Screens that don't use buttons can ignore this entirely.
    // ======================================================================

    // Add a button to this screen.
    void AddButton(std::shared_ptr<UIButton> button);

    // Render all buttons.
    void RenderButtons(Game::RendererSystem* rendererSystem);

    // Navigation helpers.
    void SelectNextButton();
    void SelectPreviousButton();
    void ActivateSelectedButton();

protected:
    std::vector<std::shared_ptr<UIButton>> m_buttons;
    int m_selectedButton = 0;
};

#endif // UIScreen_h
