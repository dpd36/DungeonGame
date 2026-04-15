#ifndef DummyScreen_h
#define DummyScreen_h

#include "Game/UI/UIScreen.h"

// ============================================================================
//  DummyScreen
// ----------------------------------------------------------------------------
//  A minimal UIScreen implementation used for validating UIManager behavior.
//  This screen logs all lifecycle events (OnEnter, OnExit, OnUpdate, OnInput,
//  OnRender) to the DebugOverlay. It does not draw any UI elements.
//
//  Primary Use Cases:
//    - Verifying UIManager push/pop behavior
//    - Testing ESC handling and screen stack transitions
//    - Ensuring UI lifecycle events fire in the correct order
//    - Debugging UIManager integration with GameControlLoop
//
//  Architectural Notes:
//    - DummyScreen is intentionally simple and should never ship in production.
//    - It demonstrates the UIScreen contract without introducing UI complexity.
// ============================================================================
class DummyScreen : public UIScreen
{
public:
    // ------------------------------------------------------------------------
    // Constructor
    // ------------------------------------------------------------------------
    // name:
    //   A label used in debug logs to identify this screen instance.
    explicit DummyScreen(const char* name);

    // Destructor logs destruction for debugging purposes.
    virtual ~DummyScreen();

    // ------------------------------------------------------------------------
    // Lifecycle: Enter
    // ------------------------------------------------------------------------
    // Logs that the screen has become active.
    virtual void OnEnter() override;

    // ------------------------------------------------------------------------
    // Lifecycle: Exit
    // ------------------------------------------------------------------------
    // Logs that the screen is being removed from the stack.
    virtual void OnExit() override;

    // ------------------------------------------------------------------------
    // Update
    // ------------------------------------------------------------------------
    // Logs per-frame update calls.
    virtual void OnUpdate(float dT) override;

    // ------------------------------------------------------------------------
    // Input Handling
    // ------------------------------------------------------------------------
    // Logs input events routed through the InputSystem.
    virtual void OnInput(ECS::InputSystem* inputSystem) override;

    // ------------------------------------------------------------------------
    // Rendering
    // ------------------------------------------------------------------------
    // Logs render calls. Does not draw anything.
    virtual void OnRender(Game::RendererSystem* rendererSystem) override;

private:
    const char* name;   // Identifier used in debug logs
};

#endif // DummyScreen_h
