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
static constexpr int k_optH      = 36;
static constexpr int k_numSizes  = 3;
static constexpr int k_numDiffs  = 4;
static constexpr int k_numBiomes  = 3;
static constexpr int k_numClasses = 2;
static constexpr int k_contentH   = 650;

static constexpr const char* k_sizeLabels [k_numSizes]   = { "Small",  "Medium",  "Large"   };
static constexpr const char* k_diffLabels [k_numDiffs]   = { "Easy",   "Normal",  "Hard",   "Nightmare" };
static constexpr const char* k_biomeLabels[k_numBiomes]  = { "Cave",   "Forest",  "Dungeon" };
static constexpr const char* k_classLabels[k_numClasses] = { "Knight", "Rogue" };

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
{// Suppress button navigation while a dropdown is consuming keyboard input.
    if (m_sizeDropdownOpen || m_diffDropdownOpen || m_biomeDropdownOpen)
        return;

    
    m_sizeDropdownOpen  = false;  m_sizeHoverIndex  = -1;
    m_diffDropdownOpen  = false;  m_diffHoverIndex  = -1;
    m_biomeDropdownOpen = false;  m_biomeHoverIndex = -1;
}

void ScreenNewGameWorld::Confirm()
{
    if (m_onConfirm)
        m_onConfirm(m_options);
}

// ============================================================================
// Input
// ============================================================================
void ScreenNewGameWorld::OnInput(ECS::UIInputSystem* inputSystem)
{
    // Suppress button navigation while a dropdown is consuming keyboard input.
    if (m_sizeDropdownOpen || m_diffDropdownOpen || m_biomeDropdownOpen)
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
                m_options.worldSizeIndex = (m_options.worldSizeIndex - 1 + k_numSizes) % k_numSizes;
                m_sizeHoverIndex = m_options.worldSizeIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_DOWN)
            {
                m_options.worldSizeIndex = (m_options.worldSizeIndex + 1) % k_numSizes;
                m_sizeHoverIndex = m_options.worldSizeIndex;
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
                m_options.difficultyIndex = (m_options.difficultyIndex - 1 + k_numDiffs) % k_numDiffs;
                m_diffHoverIndex = m_options.difficultyIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_DOWN)
            {
                m_options.difficultyIndex = (m_options.difficultyIndex + 1) % k_numDiffs;
                m_diffHoverIndex = m_options.difficultyIndex;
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
        else if (m_biomeDropdownOpen)
        {
            if (e.key.keysym.sym == SDLK_UP)
            {
                m_options.biomeIndex = (m_options.biomeIndex - 1 + k_numBiomes) % k_numBiomes;
                m_biomeHoverIndex = m_options.biomeIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_DOWN)
            {
                m_options.biomeIndex = (m_options.biomeIndex + 1) % k_numBiomes;
                m_biomeHoverIndex = m_options.biomeIndex;
                return true;
            }
            if (e.key.keysym.sym == SDLK_RETURN || e.key.keysym.sym == SDLK_SPACE)
            {
                m_biomeDropdownOpen = false; m_biomeHoverIndex = -1;
                return true;
            }
            if (e.key.keysym.sym == SDLK_ESCAPE)
            {
                m_biomeDropdownOpen = false; m_biomeHoverIndex = -1;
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
        m_sizeHoverIndex  = -1;
        m_diffHoverIndex  = -1;
        m_biomeHoverIndex = -1;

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

        if (m_sizeDropdownOpen  && m_sizeDropdownRect.w  > 0)
            m_sizeHoverIndex  = hitInList(m_sizeDropdownRect,  k_numSizes);
        if (m_diffDropdownOpen  && m_diffDropdownRect.w  > 0)
            m_diffHoverIndex  = hitInList(m_diffDropdownRect,  k_numDiffs);
        if (m_biomeDropdownOpen && m_biomeDropdownRect.w > 0)
            m_biomeHoverIndex = hitInList(m_biomeDropdownRect, k_numBiomes);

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
                m_sizeDropdownOpen  = !m_sizeDropdownOpen;
                m_diffDropdownOpen  = false; m_diffHoverIndex  = -1;
                m_biomeDropdownOpen = false; m_biomeHoverIndex = -1;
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
                        m_options.worldSizeIndex = i;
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
                m_diffDropdownOpen  = !m_diffDropdownOpen;
                m_sizeDropdownOpen  = false; m_sizeHoverIndex  = -1;
                m_biomeDropdownOpen = false; m_biomeHoverIndex = -1;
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
                        m_options.difficultyIndex = i;
                        m_diffDropdownOpen = false; m_diffHoverIndex = -1;
                        return true;
                    }
                }
                m_diffDropdownOpen = false; m_diffHoverIndex = -1;
                return false;
            }
        }

        // ---- Biome dropdown ----
        if (m_biomeDropdownRect.w > 0)
        {
            const SDL_Rect& dr = m_biomeDropdownRect;
            if (mx >= dr.x && mx <= dr.x + dr.w && my >= dr.y && my <= dr.y + dr.h)
            {
                m_biomeDropdownOpen = !m_biomeDropdownOpen;
                m_sizeDropdownOpen  = false; m_sizeHoverIndex  = -1;
                m_diffDropdownOpen  = false; m_diffHoverIndex  = -1;
                return true;
            }
            if (m_biomeDropdownOpen)
            {
                for (int i = 0; i < k_numBiomes; ++i)
                {
                    const int optY = dr.y + dr.h + i * k_optH;
                    if (mx >= dr.x && mx <= dr.x + dr.w &&
                        my >= optY  && my <= optY + k_optH)
                    {
                        m_options.biomeIndex = i;
                        m_biomeDropdownOpen = false; m_biomeHoverIndex = -1;
                        return true;
                    }
                }
                m_biomeDropdownOpen = false; m_biomeHoverIndex = -1;
                return false;
            }
        }

        // ---- Player Class radio buttons ----
        for (int i = 0; i < k_numClasses; ++i)
        {
            const SDL_Rect& r = m_classRadioRects[i];
            if (r.w > 0 && mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h)
            {
                m_options.playerClassIndex = i;
                CloseAllDropdowns();
                return true;
            }
        }

        // Close any open dropdown when clicking elsewhere
        if (m_sizeDropdownOpen || m_diffDropdownOpen || m_biomeDropdownOpen)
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
        k_sizeLabels[m_options.worldSizeIndex], m_sizeDropdownRect, { 220, 220, 220, 255 });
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
        k_diffLabels[m_options.difficultyIndex], m_diffDropdownRect, { 220, 220, 220, 255 });
    rendererSystem->DrawTextCentered("default", m_diffDropdownOpen ? "^" : "v",
        { dropX + dropW - 34, diffY + 4, 28, dropBH - 8 }, { 180, 180, 200, 255 });

    // ---- Biome bar ----
    const int biomeY = viewportTopY + 200 - m_scrollY;
    rendererSystem->DrawTextCentered("default", "Biome",
        { lblX, biomeY, lblW, dropBH }, labelColor);
    m_biomeDropdownRect = { dropX, biomeY, dropW, dropBH };
    rendererSystem->DrawFilledRect(m_biomeDropdownRect, { 50, 50, 70, 255 });
    rendererSystem->DrawRect(m_biomeDropdownRect, { 160, 160, 200, 255 });
    rendererSystem->DrawTextCentered("default",
        k_biomeLabels[m_options.biomeIndex], m_biomeDropdownRect, { 220, 220, 220, 255 });
    rendererSystem->DrawTextCentered("default", m_biomeDropdownOpen ? "^" : "v",
        { dropX + dropW - 34, biomeY + 4, 28, dropBH - 8 }, { 180, 180, 200, 255 });

    // ---- Seed note ----
    const int seedY = viewportTopY + 310 - m_scrollY;
    rendererSystem->DrawTextCentered("default", "Seed: Random",
        { 0, seedY, screenW, dropBH }, { 120, 120, 120, 255 });

    // ---- Player Class (radio buttons) ----
    const int classY   = viewportTopY + 390 - m_scrollY;
    const int radioW   = 110;
    const int radioGap = 8;
    rendererSystem->DrawTextCentered("default", "Player Class",
        { lblX, classY, lblW, dropBH }, labelColor);
    for (int i = 0; i < k_numClasses; ++i)
    {
        m_classRadioRects[i] = { dropX + i * (radioW + radioGap), classY, radioW, dropBH };
        const SDL_Rect& r = m_classRadioRects[i];
        const bool sel = (m_options.playerClassIndex == i);
        rendererSystem->DrawFilledRect(r, sel ? SDL_Color{70, 100, 160, 255} : SDL_Color{50, 50, 70, 255});
        rendererSystem->DrawRect(r,      sel ? SDL_Color{160, 200, 255, 255} : SDL_Color{160, 160, 200, 255});
        rendererSystem->DrawTextCentered("default", k_classLabels[i], r, { 220, 220, 220, 255 });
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
        renderOptions(m_sizeDropdownRect,  k_sizeLabels,  k_numSizes,
                      m_options.worldSizeIndex,  m_sizeHoverIndex);
    else if (m_diffDropdownOpen)
        renderOptions(m_diffDropdownRect,  k_diffLabels,  k_numDiffs,
                      m_options.difficultyIndex, m_diffHoverIndex);
    else if (m_biomeDropdownOpen)
        renderOptions(m_biomeDropdownRect, k_biomeLabels, k_numBiomes,
                      m_options.biomeIndex,      m_biomeHoverIndex);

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
