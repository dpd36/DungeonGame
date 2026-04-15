#include "Game/UI/DummyScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <string>

// ============================================================================
//  DummyScreen
// ----------------------------------------------------------------------------
//  A minimal UIScreen implementation used exclusively for validating the
//  UIManager lifecycle and screen stack behavior.
//
//  This class logs every lifecycle event (creation, destruction, OnEnter,
//  OnExit, OnUpdate, OnInput, OnRender) to the DebugOverlay. It does not
//  render any UI elements or consume input.
//
//  Primary Use Cases:
//    - Verifying UIManager push/pop correctness
//    - Ensuring lifecycle events fire in the correct order
//    - Debugging UIManager integration with GameControlLoop
//    - Testing ESC behavior and screen transitions
//
//  Architectural Notes:
//    - DummyScreen is not intended for production.
//    - It demonstrates the UIScreen contract with zero UI complexity.
// ============================================================================

DummyScreen::DummyScreen(const char* screenName)
    : name(screenName)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] created";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg.c_str());
}

DummyScreen::~DummyScreen()
{
    std::string msg = "DummyScreen[" + std::string(name) + "] destroyed";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg.c_str());
}

// ============================================================================
//  OnEnter
// ----------------------------------------------------------------------------
//  Called when the screen is pushed onto the UIManager stack.
//  Logs activation for debugging.
// ============================================================================
void DummyScreen::OnEnter()
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnEnter()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg.c_str());
}

// ============================================================================
//  OnExit
// ----------------------------------------------------------------------------
//  Called when the screen is popped from the UIManager stack.
//  Logs deactivation for debugging.
// ============================================================================
void DummyScreen::OnExit()
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnExit()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg.c_str());
}

// ============================================================================
//  OnUpdate
// ----------------------------------------------------------------------------
//  Called once per frame while this screen is active.
//  Logs update calls and delta time.
// ============================================================================
void DummyScreen::OnUpdate(float dT)
{
    std::string msg =
        "DummyScreen[" + std::string(name) + "] OnUpdate(dT=" + std::to_string(dT) + ")";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}

// ============================================================================
//  OnInput
// ----------------------------------------------------------------------------
//  Called once per frame with the injected InputSystem.
//  Logs that input was received. Does not consume or process input.
// ============================================================================
void DummyScreen::OnInput(ECS::InputSystem* inputSystem)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnInput()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}

// ============================================================================
//  OnRender
// ----------------------------------------------------------------------------
//  Called once per frame to render the screen.
//  DummyScreen does not draw anything; it only logs the call.
// ============================================================================
void DummyScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnRender()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}
