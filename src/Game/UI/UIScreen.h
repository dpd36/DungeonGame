#ifndef UIScreen_h
#define UIScreen_h

struct InputSnapshot;

/**
 * @class UIScreen
 * @brief Base class for UI overlays/menus/screens.
 *
 * Each screen handles a single UI context (main menu, inventory, dialogue, etc).
 * The UIManager owns a stack of screens and manages their lifecycle.
 *
 * Lifecycle:
 *   • OnEnter() - Setup when pushed
 *   • OnUpdate(dt) - Logic update
 *   • OnInput(input) - Handle input snapshot
 *   • OnRender() - Render (screens issue drawing commands through RendererSystem if needed)
 *   • OnExit() - Cleanup when popped
 */
class UIScreen
{
protected:
    UIScreen() = default;
    
public:
    virtual ~UIScreen() = default;
    
    /// Called when screen is pushed onto stack
    virtual void OnEnter() {}
    
    /// Called when screen is popped from stack
    virtual void OnExit() {}
    
    /// Update screen logic
    virtual void OnUpdate(float dT) = 0;
    
    /// Handle input snapshot delivered by UIManager
    virtual void OnInput(const InputSnapshot& input) {}
    
    /// Render screen (issue drawing commands through RendererSystem if needed)
    virtual void OnRender() = 0;
};

#endif // UIScreen_h