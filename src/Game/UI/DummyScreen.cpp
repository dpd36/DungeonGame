#include "Game/UI/DummyScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <string>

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

void DummyScreen::OnEnter()
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnEnter()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg.c_str());
}

void DummyScreen::OnExit()
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnExit()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg.c_str());
}

void DummyScreen::OnUpdate(float dT)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnUpdate(dT=" + std::to_string(dT) + ")";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}

void DummyScreen::OnInput(ECS::InputSystem* inputSystem)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnInput()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}

void DummyScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] OnRender()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}
