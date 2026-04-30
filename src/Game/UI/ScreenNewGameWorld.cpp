#include "Game/UI/ScreenNewGameWorld.h"
#include "Game/UI/MenuUIButton.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include "ECS/Systems/UIInputSystem.h"
#include <SDL.h>
#include <algorithm>
#include <string>

// ============================================================================
// Constants
// ============================================================================
static constexpr int k_optH            = 36;
static constexpr int k_numSizes        = 3;
static constexpr int k_numDiffs        = 4;
static constexpr int k_numChestChances = 7;
static constexpr int k_numBiomes       = 4;
static constexpr int k_numClasses      = 2;
static constexpr int k_contentH        = 780;

static constexpr const char* k_sizeLabels       [k_numSizes]        = { "Small",   "Medium",  "Large"    };
static constexpr const char* k_diffLabels       [k_numDiffs]        = { "Easy",    "Normal",  "Hard",    "Nightmare" };
static constexpr const char* k_chestChanceLabels[k_numChestChances] = { "0%", "5%", "15%", "25%", "40%", "60%", "100%" };
static constexpr int         k_chestChanceValues[k_numChestChances] = { 0, 5, 15, 25, 40, 60, 100 };
static constexpr const char* k_biomeLabels      [k_numBiomes]       = { "Dungeon", "Forest", "Desert", "Cave" };
static constexpr const char* k_classLabels       [k_numClasses]      = { "Knight",  "Rogue" };

// ============================================================================
// Constructor / Destructor
// ============================================================================
ScreenNewGameWorld::ScreenNewGameWorld()
{
    Game::DebugOverlay::Get().LogInfo("ScreenNewGameWorld", "ScreenNewGameWorld created");
}

ScreenNewGameWorld::~ScreenNewGameWorld()
{
    Game::DebugOverlay::Get().LogInfo("ScreenNewGameWorld", "ScreenNewGameWorld destroyed");
}

// ============================================================================
// Lifecycle
// ============================================================================
void ScreenNewGameWorld::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("ScreenNewGameWorld", "ScreenNewGameWorld entered");
}

void ScreenNewGameWorld::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("ScreenNewGameWorld", "ScreenNewGameWorld exiting");
}

void ScreenNewGameWorld::OnUpdate(float /*dT*/) {}

// ============================================================================
// Helpers
// ============================================================================
void ScreenNewGameWorld::CloseAllDropdowns()
{
    m_sizeDropdownOpen = false;  m_sizeHoverIndex = -1;
    m_diffDropdownOpen = false;  m_diffHoverIndex = -1;
}

void ScreenNewGameWorld::Confirm()
{
    if (!m_onConfirm)
        return;

    NewGameOptions opts;
<<<<<<< Updated upstream

    // Collect UI selections into the shared NewGameOptions struct.
    // This keeps the UI responsible only for reading menu choices.
    opts.worldSize  = k_sizeLabels[m_sizeSelIndex];
    opts.difficulty = k_diffLabels[m_diffSelIndex];
    opts.playerType = k_classLabels[m_classSelIndex];
    opts.seed       = m_options.seed;

    if (m_dungeonSelected) opts.biomes.push_back("Dungeon");
    if (m_forestSelected)  opts.biomes.push_back("Forest");
    if (m_desertSelected)  opts.biomes.push_back("Desert");
    if (m_caveSelected)    opts.biomes.push_back("Cave");
=======
    opts.worldSize     = k_sizeLabels[m_sizeSelIndex];
    opts.difficulty    = k_diffLabels[m_diffSelIndex];
    opts.playerClass   = k_classLabels[m_classSelIndex];
    opts.useRandomSeed = m_options.useRandomSeed;
    opts.seed          = m_options.seed;
    opts.worldNodeCap  = m_options.worldNodeCap;
    opts.chestSpawnChancePercent = k_chestChanceValues[m_chestChanceIndex];

    opts.dungeonScore = 5;
    opts.forestScore = std::clamp(m_biomeScores[1], 0, 5);
    opts.desertScore = std::clamp(m_biomeScores[2], 0, 5);
    opts.caveScore = std::clamp(m_biomeScores[3], 0, 5);

    opts.selectedBiomes.push_back("Dungeon");
    if (opts.forestScore > 0) opts.selectedBiomes.push_back("Forest");
    if (opts.desertScore > 0) opts.selectedBiomes.push_back("Desert");
    if (opts.caveScore > 0) opts.selectedBiomes.push_back("Cave");
>>>>>>> Stashed changes

    if (opts.biomes.empty())
        opts.biomes.push_back("Forest");

    m_options = opts;
    m_onConfirm(opts);
}
void ScreenNewGameWorld::ApplyOptionsToUI(const NewGameOptions& opts)
{
    m_options = opts;

    // Sync saved world size to dropdown index.
    // This makes the UI show the loaded NewGameOptions value.
    for (int i = 0; i < k_numSizes; ++i)
    {
        if (opts.worldSize == k_sizeLabels[i])
        {
            m_sizeSelIndex = i;
            break;
        }
    }

    // Sync saved difficulty to dropdown index.
    // This makes saved difficulty persist visually after restart.
    for (int i = 0; i < k_numDiffs; ++i)
    {
        if (opts.difficulty == k_diffLabels[i])
        {
            m_diffSelIndex = i;
            break;
        }
    }

    // Sync saved player type to class selection.
    // This keeps player type consistent with the saved JSON.
    for (int i = 0; i < k_numClasses; ++i)
    {
        if (opts.playerType == k_classLabels[i])
        {
            m_classSelIndex = i;
            break;
        }
    }

    // Sync saved biome list to toggle states.
    // This prevents the UI from always showing the hardcoded defaults.
    m_dungeonSelected = false;
    m_forestSelected  = false;
    m_desertSelected  = false;
    m_caveSelected    = false;

    for (const std::string& biome : opts.biomes)
    {
        if (biome == "Dungeon") m_dungeonSelected = true;
        if (biome == "Forest")  m_forestSelected  = true;
        if (biome == "Desert")  m_desertSelected  = true;
        if (biome == "Cave")    m_caveSelected    = true;
    }

    // Keep one safe biome selected so generation never receives an empty list.
    if (!m_dungeonSelected && !m_forestSelected &&
        !m_desertSelected && !m_caveSelected)
    {
        m_forestSelected = true;
    }
}
// ============================================================================
// Input
// ============================================================================
void ScreenNewGameWorld::OnInput(ECS::UIInputSystem* inputSystem)
{
    // Suppress button navigation while a dropdown is consuming keyboard input.
    if (m_sizeDropdownOpen || m_diffDropdownOpen)
        return;

    UIScreen::OnInput(inputSystem);
}

// ============================================================================
// Events
// ============================================================================
bool ScreenNewGameWorld::OnEvent(const SDL_Event& e)
{
    // ---- Mouse wheel: scroll content ----
    if (e.type == SDL_MOUSEWHEEL)
    {
        m_scrollY -= e.wheel.y * 30;
        return true;
    }

    // ---- Release scrollbar drag ----
    if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT)
    {
        m_isDraggingScroll = false;
        return false;
    }

    // ---- Arrow key navigation inside open dropdown ----
    if (e.type == SDL_KEYDOWN)
    {
        if (m_sizeDropdownOpen)
        {
            if (e.key.keysym.sym == SDLK_UP)
            {
                m_sizeSelIndex = (m_sizeSelIndex - 1 + k_numSizes) % k_numSizes;
                m_sizeHoverIndex = m_sizeSelIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_DOWN)
            {
                m_sizeSelIndex = (m_sizeSelIndex + 1) % k_numSizes;
                m_sizeHoverIndex = m_sizeSelIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_SPACE)
            {
                m_sizeDropdownOpen = false; m_sizeHoverIndex = -1;
                return true;
            }
            if (e.key.keysym.sym == SDLK_ESCAPE)
            {
                m_sizeDropdownOpen = false; m_sizeHoverIndex = -1;
                return true;
            }
        }
        else if (m_diffDropdownOpen)
        {
            if (e.key.keysym.sym == SDLK_UP)
            {
                m_diffSelIndex = (m_diffSelIndex - 1 + k_numDiffs) % k_numDiffs;
                m_diffHoverIndex = m_diffSelIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_DOWN)
            {
                m_diffSelIndex = (m_diffSelIndex + 1) % k_numDiffs;
                m_diffHoverIndex = m_diffSelIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_SPACE)
            {
                m_diffDropdownOpen = false; m_diffHoverIndex = -1;
                return true;
            }
            if (e.key.keysym.sym == SDLK_ESCAPE)
            {
                m_diffDropdownOpen = false; m_diffHoverIndex = -1;
                return true;
            }
        }
    }

    // ---- Mouse motion: hover highlighting ----
    if (e.type == SDL_MOUSEMOTION)
    {
        const int mx = e.motion.x;
        const int my = e.motion.y;

        // Reset hover first
        m_sizeHoverIndex = -1;
        m_diffHoverIndex = -1;

        auto hitInList = [&](const SDL_Rect& bar, int count) -> int
        {
            for (int i = 0; i < count; ++i)
            {
                const int optY = bar.y + bar.h + i * k_optH;
                if (mx >= bar.x && mx <= bar.x + bar.w &&
                    my >= optY   && my <= optY + k_optH)
                    return i;
            }
            return -1;
        };

        if (m_sizeDropdownOpen && m_sizeDropdownRect.w > 0)
            m_sizeHoverIndex = hitInList(m_sizeDropdownRect, k_numSizes);
        if (m_diffDropdownOpen && m_diffDropdownRect.w > 0)
            m_diffHoverIndex = hitInList(m_diffDropdownRect, k_numDiffs);

        // Also handle scrollbar drag
        if (m_isDraggingScroll && m_scrollTrack.h > 0 && m_scrollThumb.h > 0)
        {
            const int maxScroll = std::max(1, k_contentH - m_scrollTrack.h);
            const int dy        = my - m_scrollDragAnchorY;
            m_scrollY = m_scrollDragAnchorScrollY
                      + (dy * maxScroll) / std::max(1, m_scrollTrack.h - m_scrollThumb.h);
            m_scrollY = std::clamp(m_scrollY, 0, maxScroll);
            return true;
        }
        return false;
    }

    // ---- Mouse button down ----
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
    {
        const int mx = e.button.x;
        const int my = e.button.y;

        // Scrollbar thumb drag start
        if (m_scrollThumb.w > 0 &&
            mx >= m_scrollThumb.x && mx <= m_scrollThumb.x + m_scrollThumb.w &&
            my >= m_scrollThumb.y && my <= m_scrollThumb.y + m_scrollThumb.h)
        {
            m_isDraggingScroll        = true;
            m_scrollDragAnchorY       = my;
            m_scrollDragAnchorScrollY = m_scrollY;
            return true;
        }

        // ---- World Size dropdown ----
        if (m_sizeDropdownRect.w > 0)
        {
            const SDL_Rect& dr = m_sizeDropdownRect;
            if (mx >= dr.x && mx <= dr.x + dr.w && my >= dr.y && my <= dr.y + dr.h)
            {
                m_sizeDropdownOpen = !m_sizeDropdownOpen;
                m_diffDropdownOpen = false; m_diffHoverIndex = -1;
                return true;
            }
            if (m_sizeDropdownOpen)
            {
                for (int i = 0; i < k_numSizes; ++i)
                {
                    const int optY = dr.y + dr.h + i * k_optH;
                    if (mx >= dr.x && mx <= dr.x + dr.w &&
                        my >= optY  && my <= optY + k_optH)
                    {
                        m_sizeSelIndex = i;
                        m_sizeDropdownOpen = false; m_sizeHoverIndex = -1;
                        return true;
                    }
                }
                m_sizeDropdownOpen = false; m_sizeHoverIndex = -1;
                return false;
            }
        }

        // ---- Difficulty dropdown ----
        if (m_diffDropdownRect.w > 0)
        {
            const SDL_Rect& dr = m_diffDropdownRect;
            if (mx >= dr.x && mx <= dr.x + dr.w && my >= dr.y && my <= dr.y + dr.h)
            {
                m_diffDropdownOpen = !m_diffDropdownOpen;
                m_sizeDropdownOpen = false; m_sizeHoverIndex = -1;
                return true;
            }
            if (m_diffDropdownOpen)
            {
                for (int i = 0; i < k_numDiffs; ++i)
                {
                    const int optY = dr.y + dr.h + i * k_optH;
                    if (mx >= dr.x && mx <= dr.x + dr.w &&
                        my >= optY  && my <= optY + k_optH)
                    {
                        m_diffSelIndex = i;
                        m_diffDropdownOpen = false; m_diffHoverIndex = -1;
                        return true;
                    }
                }
                m_diffDropdownOpen = false; m_diffHoverIndex = -1;
                return false;
            }
        }

        // ---- Biome score sliders ----
        for (int i = 0; i < k_numBiomes; ++i)
        {
            const SDL_Rect& r = m_biomeSliderRects[i];
            if (r.w > 0 && mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h)
            {
                if (i == 0)
                    m_biomeScores[i] = 5;
                else
                {
                    const int relX = std::clamp(mx - r.x, 0, r.w);
                    m_biomeScores[i] = std::clamp((relX * 5 + r.w / 2) / std::max(1, r.w), 0, 5);
                }
                CloseAllDropdowns();
                return true;
            }
        }

        // ---- Chest chance cycle button ----
        if (m_chestChanceRect.w > 0 &&
            mx >= m_chestChanceRect.x && mx <= m_chestChanceRect.x + m_chestChanceRect.w &&
            my >= m_chestChanceRect.y && my <= m_chestChanceRect.y + m_chestChanceRect.h)
        {
            m_chestChanceIndex = (m_chestChanceIndex + 1) % k_numChestChances;
            CloseAllDropdowns();
            return true;
        }

        // ---- Player Class toggles ----
        for (int i = 0; i < k_numClasses; ++i)
        {
            const SDL_Rect& r = m_classToggleRects[i];
            if (r.w > 0 && mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h)
            {
                m_classSelIndex = i;
                CloseAllDropdowns();
                return true;
            }
        }

        // Close any open dropdown when clicking elsewhere
        if (m_sizeDropdownOpen || m_diffDropdownOpen)
        {
            CloseAllDropdowns();
            return false;
        }
    }

    return false;
}

// ============================================================================
// Render
// ============================================================================
void ScreenNewGameWorld::OnRender(Game::RendererSystem* rendererSystem)
{
    if (!rendererSystem)
        return;

    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    // ---- Background ----
    rendererSystem->DrawFilledRect({ 0, 0, screenW, screenH }, { 20, 20, 30, 230 });

    // ---- Title ----
    rendererSystem->DrawTextCentered("title", "New Game",
        { 0, 30, screenW, 70 }, { 220, 200, 100, 255 });

    // ---- Scrollable viewport ----
    const int viewportTopY = 110;
    const int viewportBotY = screenH - 100;
    const int viewportH    = viewportBotY - viewportTopY;

    SDL_Renderer* sdl = rendererSystem->GetSDLRenderer();
    SDL_Rect clipRect = { 0, viewportTopY, screenW, viewportH };
    SDL_RenderSetClipRect(sdl, &clipRect);

    // Clamp scroll
    const int maxScroll = std::max(0, k_contentH - viewportH);
    m_scrollY = std::clamp(m_scrollY, 0, maxScroll);

    // ---- Dropdown layout ----
    const SDL_Color labelColor = { 180, 180, 210, 255 };
    const int dropW  = 220;
    const int dropBH = 36;
    const int dropX  = (screenW + 60) / 2;
    const int lblX   = dropX - 260;
    const int lblW   = 240;

    if (!m_initialized)
    {
        const int startBtnW = 220;
        const int backBtnW  = 160;
        const int gap       = 20;
        const int totalW    = startBtnW + backBtnW + gap;
        const int btnY      = screenH - 70;
        const int startX    = (screenW - totalW) / 2;
        const int backX     = startX + startBtnW + gap;

        AddButton(std::make_shared<MenuUIButton>(
            "Create World",
            SDL_Rect{ startX, btnY, startBtnW, 40 },
            [this]{ Confirm(); },
            SDL_Color{ 50, 120, 50, 220 },
            SDL_Color{ 80, 180, 80, 255 }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Back",
            SDL_Rect{ backX, btnY, backBtnW, 40 },
            [this]{ if (m_onBack) m_onBack(); },
            SDL_Color{ 50, 50, 50, 220 },
            SDL_Color{ 100, 100, 180, 255 }
        ));

        m_initialized = true;
    }

    // ---- World Size bar ----
    const int sizeY = viewportTopY + 20 - m_scrollY;
    rendererSystem->DrawTextCentered("default", "World Size",
        { lblX, sizeY, lblW, dropBH }, labelColor);
    m_sizeDropdownRect = { dropX, sizeY, dropW, dropBH };
    rendererSystem->DrawFilledRect(m_sizeDropdownRect, { 50, 50, 70, 255 });
    rendererSystem->DrawRect(m_sizeDropdownRect, { 160, 160, 200, 255 });
    rendererSystem->DrawTextCentered("default",
        k_sizeLabels[m_sizeSelIndex], m_sizeDropdownRect, { 220, 220, 220, 255 });
    rendererSystem->DrawTextCentered("default", m_sizeDropdownOpen ? "^" : "v",
        { dropX + dropW - 34, sizeY + 4, 28, dropBH - 8 }, { 180, 180, 200, 255 });

    // ---- Difficulty bar ----
    const int diffY = viewportTopY + 110 - m_scrollY;
    rendererSystem->DrawTextCentered("default", "Difficulty",
        { lblX, diffY, lblW, dropBH }, labelColor);
    m_diffDropdownRect = { dropX, diffY, dropW, dropBH };
    rendererSystem->DrawFilledRect(m_diffDropdownRect, { 50, 50, 70, 255 });
    rendererSystem->DrawRect(m_diffDropdownRect, { 160, 160, 200, 255 });
    rendererSystem->DrawTextCentered("default",
        k_diffLabels[m_diffSelIndex], m_diffDropdownRect, { 220, 220, 220, 255 });
    rendererSystem->DrawTextCentered("default", m_diffDropdownOpen ? "^" : "v",
        { dropX + dropW - 34, diffY + 4, 28, dropBH - 8 }, { 180, 180, 200, 255 });

    // ---- Chest spawn chance cycle ----
    const int chestChanceY = viewportTopY + 155 - m_scrollY;
    rendererSystem->DrawTextCentered("default", "Chest Spawn Chance",
        { lblX, chestChanceY, lblW, dropBH }, labelColor);
    m_chestChanceRect = { dropX, chestChanceY, dropW, dropBH };
    rendererSystem->DrawFilledRect(m_chestChanceRect, { 50, 50, 70, 255 });
    rendererSystem->DrawRect(m_chestChanceRect, { 160, 160, 200, 255 });
    rendererSystem->DrawTextCentered("default",
        k_chestChanceLabels[m_chestChanceIndex], m_chestChanceRect, { 220, 220, 220, 255 });
    rendererSystem->DrawTextCentered("default", ">",
        { dropX + dropW - 34, chestChanceY + 4, 28, dropBH - 8 }, { 180, 180, 200, 255 });

    // ---- Biome score sliders ----
    const int biomeY = viewportTopY + 240 - m_scrollY;
    const int biomeRowH = 52;
    const int sliderW = 260;
    const int sliderH = 22;
    const int sliderX = dropX;
    const int biomeLabelX = sliderX - 160;
    rendererSystem->DrawTextCentered("default", "Biome Weights (0-5)",
        { 0, biomeY - 36, screenW, dropBH }, labelColor);
    for (int i = 0; i < k_numBiomes; ++i)
    {
        const int rowY = biomeY + i * biomeRowH;
        const SDL_Rect sliderRect = { sliderX, rowY, sliderW, sliderH };
        m_biomeSliderRects[i] = sliderRect;
        if (i == 0)
            m_biomeScores[i] = 5;
        const int score = std::clamp(m_biomeScores[i], 0, 5);
        const int fillW = (sliderRect.w * score) / 5;

        std::string biomeText = std::string(k_biomeLabels[i]) + (i == 0 ? " (Locked)" : "");
        rendererSystem->DrawTextCentered("default", biomeText,
            { biomeLabelX, rowY - 6, 150, dropBH }, labelColor);
        rendererSystem->DrawFilledRect(sliderRect, { 42, 42, 58, 255 });
        rendererSystem->DrawFilledRect({ sliderRect.x, sliderRect.y, fillW, sliderRect.h },
            i == 0 ? SDL_Color{ 110, 120, 170, 255 } : SDL_Color{ 80, 130, 95, 255 });
        rendererSystem->DrawRect(sliderRect, { 160, 160, 200, 255 });
        rendererSystem->DrawTextCentered("default", std::to_string(score),
            { sliderRect.x + sliderRect.w + 12, rowY - 6, 32, dropBH }, { 220, 220, 220, 255 });
    }

    // ---- Seed note ----
    const int seedY = viewportTopY + 470 - m_scrollY;
    rendererSystem->DrawTextCentered("default", "Seed: Random",
        { 0, seedY, screenW, dropBH }, { 120, 120, 120, 255 });

    // ---- Player Class toggles ----
    const int classLabelY = viewportTopY + 540 - m_scrollY;
    const int classToggleW = 160;
    const int classToggleH = 44;
    const int classToggleGap = 10;
    rendererSystem->DrawTextCentered("default", "Player Class",
        { 0, classLabelY, screenW, dropBH }, labelColor);
    {
        const int btnY      = classLabelY + dropBH + 6;
        const int totalW    = k_numClasses * classToggleW + (k_numClasses - 1) * classToggleGap;
        const int btnStartX = (screenW - totalW) / 2;
        for (int i = 0; i < k_numClasses; ++i)
        {
            m_classToggleRects[i] = { btnStartX + i * (classToggleW + classToggleGap), btnY, classToggleW, classToggleH };
            const SDL_Rect& r = m_classToggleRects[i];
            const bool sel = (m_classSelIndex == i);
            rendererSystem->DrawFilledRect(r, sel ? SDL_Color{70, 100, 160, 255} : SDL_Color{50, 50, 70, 255});
            rendererSystem->DrawRect(r,      sel ? SDL_Color{160, 200, 255, 255} : SDL_Color{160, 160, 200, 255});
            rendererSystem->DrawTextCentered("default", k_classLabels[i], r, { 220, 220, 220, 255 });
        }
    }

    // ---- Open dropdown option list (rendered last — covers other bars) ----
    auto renderOptions = [&](const SDL_Rect& bar, const char* const* labels, int count,
                              int selected, int hovered)
    {
        for (int i = 0; i < count; ++i)
        {
            SDL_Rect opt = { bar.x, bar.y + bar.h + i * k_optH, bar.w, k_optH };
            SDL_Color bg;
            if (i == selected)
                bg = { 70, 100, 160, 255 };
            else if (i == hovered)
                bg = { 80, 80, 110, 255 };
            else
                bg = { 35, 35, 50, 255 };
            rendererSystem->DrawFilledRect(opt, bg);
            rendererSystem->DrawRect(opt, { 120, 120, 160, 255 });
            rendererSystem->DrawTextCentered("default", labels[i], opt, { 220, 220, 220, 255 });
        }
    };

    if (m_sizeDropdownOpen)
        renderOptions(m_sizeDropdownRect, k_sizeLabels, k_numSizes,
                      m_sizeSelIndex, m_sizeHoverIndex);
    else if (m_diffDropdownOpen)
        renderOptions(m_diffDropdownRect, k_diffLabels, k_numDiffs,
                      m_diffSelIndex, m_diffHoverIndex);

    SDL_RenderSetClipRect(sdl, nullptr);

    // ---- Scrollbar ----
    {
        const int trackX = screenW - 18;
        m_scrollTrack = { trackX, viewportTopY, 12, viewportH };

        if (k_contentH > viewportH)
        {
            const int thumbH = std::max(30, viewportH * viewportH / k_contentH);
            const int thumbY = viewportTopY + (m_scrollY * (viewportH - thumbH))
                                / std::max(1, maxScroll);
            m_scrollThumb = { trackX, thumbY, 12, thumbH };

            rendererSystem->DrawFilledRect(m_scrollTrack, { 30, 30, 40, 200 });
            rendererSystem->DrawFilledRect(m_scrollThumb, { 100, 100, 160, 255 });
        }
    }

    // ---- Pinned buttons ----
    RenderButtons(rendererSystem);
}
