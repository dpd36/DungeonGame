#include "Game/UI/DummyScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <string>
#include <iostream>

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

void DummyScreen::Update(float dT)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] Update(dT=" + std::to_string(dT) + ")";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}

void DummyScreen::Render(SDL_Renderer* renderer)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] Render()";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
}

bool DummyScreen::HandleInput(const SDL_Event& event)
{
    std::string msg = "DummyScreen[" + std::string(name) + "] HandleInput(type=" + std::to_string(event.type) + ")";
    Game::DebugOverlay::Get().LogInfo("DummyScreen", msg);
    return false; // Not consuming input
}
