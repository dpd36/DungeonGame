#include "Game/UI/SaveLoadScreen.h"

#include "Engine/DebugSystem/DebugOverlay.h"
#include "Game/System/RendererSystem/RenderSaveLoadScreen.h"
#include "Game/UI/MenuUIButton.h"
#include "ECS/Systems/RendererSystem.h"

#include <SDL.h>
#include <string>

SaveLoadScreen::SaveLoadScreen(const char* screenName)
{
    std::string msg = "SaveLoadScreen[" + std::string(screenName) + "] created";
    Game::DebugOverlay::Get().LogInfo("SaveLoadScreen", msg.c_str());
}

SaveLoadScreen::~SaveLoadScreen()
{
    Game::DebugOverlay::Get().LogInfo("SaveLoadScreen", "SaveLoadScreen destroyed");
}

void SaveLoadScreen::RefreshSaveFiles()
{
    m_saveFiles.clear();
    if (m_onListFiles)
        m_saveFiles = m_onListFiles();

    if (m_saveFiles.empty())
    {
        m_selectedIndex = -1;
        return;
    }

    if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(m_saveFiles.size()))
        m_selectedIndex = 0;
}

void SaveLoadScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("SaveLoadScreen", "SaveLoadScreen entered");
    RefreshSaveFiles();
}

void SaveLoadScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("SaveLoadScreen", "SaveLoadScreen exiting");
}

void SaveLoadScreen::OnUpdate(float /*dT*/) {}

bool SaveLoadScreen::OnEvent(const SDL_Event& e)
{
    if (e.type == SDL_KEYDOWN)
    {
        if (e.key.keysym.sym == SDLK_UP && !m_saveFiles.empty())
        {
            m_selectedIndex = (m_selectedIndex - 1 + static_cast<int>(m_saveFiles.size()))
                           % static_cast<int>(m_saveFiles.size());
            return true;
        }
        if (e.key.keysym.sym == SDLK_DOWN && !m_saveFiles.empty())
        {
            m_selectedIndex = (m_selectedIndex + 1) % static_cast<int>(m_saveFiles.size());
            return true;
        }
    }
    return false;
}

void SaveLoadScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0;
    int screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    if (!m_initialized)
    {
        const int itemW = 300;
        const int itemH = 60;

        int startX = (screenW - itemW) / 2;
        int startY = 420;

        AddButton(std::make_shared<MenuUIButton>(
            "Load",
            SDL_Rect{ startX - 160, startY, itemW, itemH },
            [this]
            {
                if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_saveFiles.size()) && m_onLoad)
                    m_onLoad(m_saveFiles[m_selectedIndex]);
            }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Save",
            SDL_Rect{ startX + 170, startY, itemW, itemH },
            [this]
            {
                if (!m_onSave)
                    return;

                std::string filename =
                    (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_saveFiles.size()))
                        ? m_saveFiles[m_selectedIndex]
                        : "save_" + std::to_string(SDL_GetTicks()) + ".json";

                m_onSave(filename);
                RefreshSaveFiles();
            }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Delete",
            SDL_Rect{ startX - 160, startY + 70, itemW, itemH },
            [this]
            {
                if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(m_saveFiles.size()) || !m_onDelete)
                    return;

                m_onDelete(m_saveFiles[m_selectedIndex]);
                RefreshSaveFiles();
            }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Back",
            SDL_Rect{ startX + 170, startY + 70, itemW, itemH },
            [this]{ if (m_onBack) m_onBack(); }
        ));

        m_initialized = true;
    }

    const int listX = (screenW - 640) / 2;
    const int listY = 140;

    Game::SaveLoadScreenRenderData renderData{};
    renderData.titleBounds = SDL_Rect{ 0, 40, screenW, 80 };
    renderData.titleText = "Save / Load Game";
    renderData.backdropColor = SDL_Color{ 16, 16, 24, 220 };
    renderData.listBounds = SDL_Rect{ listX, listY, 640, 250 };
    renderData.saveFiles = m_saveFiles;
    renderData.selectedIndex = m_selectedIndex;
    renderData.maxVisibleRows = 6;
    rendererSystem->RenderSaveLoadScreen(renderData);

    RenderButtons(rendererSystem);
}
