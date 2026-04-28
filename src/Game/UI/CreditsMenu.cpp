#include "Game/UI/CreditsMenu.h"
#include "Game/UI/MenuUIButton.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include "ECS/Systems/UIInputSystem.h"
#include <SDL.h>
#include <algorithm>

// ============================================================================
// Credits data
// ============================================================================
struct CreditsEntry { const char* role; const char* name; };

static constexpr CreditsEntry k_credits[] = {
    { "Natural Blonde",                     "Jayden Castruita" },
    { "Tall",                               "Elisee Bamba" },
    { "Engine & ECS",                       "Conan Doyle" },
    { "Monster Energy Drink Destroyer",     "Kory Estrada" },
    { "Developer/Dungeoneer",               "Dayton Deatherage" },
    { "Jeffrey Dahmer's Friend",            "Dr. Lehr" },
    { "",                                   "" },
    { "Built with",                         "SDL2 / SDL_mixer" },
    { "",                                   "nlohmann/json" },
    { "",                                   "Dear ImGui" },
    { "",                                   "vcpkg" },
};

static constexpr int k_numCredits = static_cast<int>(sizeof(k_credits) / sizeof(k_credits[0]));
static constexpr int k_rowH       = 48;
static constexpr int k_contentH   = k_numCredits * k_rowH + 60;

// ============================================================================
// Constructor / Destructor
// ============================================================================
CreditsMenu::CreditsMenu()
{
    Game::DebugOverlay::Get().LogInfo("CreditsMenu", "CreditsMenu created");
}

CreditsMenu::~CreditsMenu()
{
    Game::DebugOverlay::Get().LogInfo("CreditsMenu", "CreditsMenu destroyed");
}

// ============================================================================
// Lifecycle
// ============================================================================
void CreditsMenu::OnEnter()
{
    m_scrollY = 0;
    Game::DebugOverlay::Get().LogInfo("CreditsMenu", "CreditsMenu entered");
}

void CreditsMenu::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("CreditsMenu", "CreditsMenu exiting");
}

void CreditsMenu::OnUpdate(float /*dT*/) {}

// ============================================================================
// Input
// ============================================================================
void CreditsMenu::OnInput(ECS::UIInputSystem* inputSystem)
{
    UIScreen::OnInput(inputSystem);
}

// ============================================================================
// Events
// ============================================================================
bool CreditsMenu::OnEvent(const SDL_Event& e)
{
    if (e.type == SDL_MOUSEWHEEL)
    {
        m_scrollY -= e.wheel.y * 30;
        return true;
    }
    return false;
}

// ============================================================================
// Render
// ============================================================================
void CreditsMenu::OnRender(Game::RendererSystem* rendererSystem)
{
    if (!rendererSystem)
        return;

    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    // Background
    rendererSystem->DrawFilledRect({ 0, 0, screenW, screenH }, { 15, 15, 25, 240 });

    // Title
    rendererSystem->DrawTextCentered("title", "Credits",
        { 0, 30, screenW, 70 }, { 220, 200, 100, 255 });

    // Scrollable viewport
    const int viewportTopY = 115;
    const int viewportBotY = screenH - 80;
    const int viewportH    = viewportBotY - viewportTopY;

    const int maxScroll = std::max(0, k_contentH - viewportH);
    m_scrollY = std::clamp(m_scrollY, 0, maxScroll);

    SDL_Renderer* sdl = rendererSystem->GetSDLRenderer();
    SDL_Rect clip = { 0, viewportTopY, screenW, viewportH };
    SDL_RenderSetClipRect(sdl, &clip);

    const int baseY = viewportTopY - m_scrollY;

    for (int i = 0; i < k_numCredits; ++i)
    {
        const int rowY = baseY + i * k_rowH;
        const CreditsEntry& e = k_credits[i];

        if (e.role[0] == '\0' && e.name[0] == '\0')
            continue;  // blank spacer row

        if (e.role[0] != '\0')
        {
            // Role label — right-aligned in left half
            rendererSystem->DrawTextCentered("times_lg", e.role,
                { 80, rowY, screenW / 2 - 100, k_rowH }, { 140, 140, 170, 255 });
        }

        if (e.name[0] != '\0')
        {
            // Name — left-aligned in right half
            rendererSystem->DrawTextCentered("times", e.name,
                { screenW / 2 + 20, rowY, screenW / 2 - 20, k_rowH }, { 220, 220, 220, 255 });
        }
    }

    SDL_RenderSetClipRect(sdl, nullptr);

    // Scrollbar
    if (k_contentH > viewportH)
    {
        const int trackX  = screenW - 18;
        const int thumbH  = std::max(30, viewportH * viewportH / k_contentH);
        const int thumbY  = viewportTopY + (m_scrollY * (viewportH - thumbH))
                            / std::max(1, maxScroll);
        rendererSystem->DrawFilledRect({ trackX, viewportTopY, 12, viewportH }, { 30, 30, 40, 200 });
        rendererSystem->DrawFilledRect({ trackX, thumbY, 12, thumbH },          { 100, 100, 160, 255 });
    }

    // Back button — lazy init
    if (!m_initialized)
    {
        const int btnW = 160;
        const int btnX = (screenW - btnW) / 2;
        const int btnY = screenH - 60;
        AddButton(std::make_shared<MenuUIButton>(
            "Back",
            SDL_Rect{ btnX, btnY, btnW, 40 },
            [this]{ if (m_onBack) m_onBack(); },
            SDL_Color{ 50, 50, 50, 220 },
            SDL_Color{ 100, 100, 180, 255 }
        ));
        m_initialized = true;
    }

    RenderButtons(rendererSystem);
}
