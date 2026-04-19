#pragma once

#include <string>

namespace Game
{
    class RendererSystem;
}

namespace ECS
{
    class UIInputSystem;
}

// ============================================================================
//  UIButton
// ----------------------------------------------------------------------------
//  Abstract base class for all interactive UI buttons.
//
//  A UIButton represents a single selectable/activatable UI element such as:
//    - Menu items (Start Game, Settings, Exit)
//    - Confirmation buttons (OK, Cancel)
//    - Inventory actions (Use, Drop, Equip)
//
//  Concrete buttons implement OnActivate() to define their behavior.
//  Rendering is delegated to OnRender(), which receives the current
//  selection state so the button can draw itself highlighted or normal.
//
//  Architectural Notes:
//  - UIButton does NOT own InputSystem or RendererSystem.
//  - UIButton does NOT interact with SDL directly.
//  - Selection state is managed externally (e.g., by UIScreen).
//  - UIButton is stateless by default; subclasses may add state.
// ============================================================================
class UIButton
{
public:
    explicit UIButton(std::string label)
        : m_label(std::move(label))
    {
    }

    virtual ~UIButton() = default;

    // Returns the display label for this button.
    const std::string& GetLabel() const { return m_label; }

    // ------------------------------------------------------------------------
    // Activate
    // ------------------------------------------------------------------------
    // Called when the user confirms this button (e.g., presses Enter/Return).
    // Pure virtual: every button must define what happens when activated.
    virtual void OnActivate() = 0;

    // ------------------------------------------------------------------------
    // Render
    // ------------------------------------------------------------------------
    // Called each frame by the owning UIScreen.
    //
    // isSelected: true if this button is currently focused/highlighted.
    //
    // Pure virtual: every button must implement its own rendering.
    virtual void OnRender(Game::RendererSystem* rendererSystem, bool isSelected) = 0;

private:
    std::string m_label;
};
