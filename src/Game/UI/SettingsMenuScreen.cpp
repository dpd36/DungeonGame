#include "Game/UI/SettingsMenuScreen.h"
#include "Game/UI/MenuUIButton.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include "ECS/Systems/UIInputSystem.h"
#include <SDL.h>
#include <algorithm>
#include <string>

// ============================================================================
// Constructor / Destructor
// ============================================================================
SettingsMenuScreen::SettingsMenuScreen()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen created");
}

SettingsMenuScreen::~SettingsMenuScreen()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen destroyed");
}

// ============================================================================
// Lifecycle: Enter
// ============================================================================
void SettingsMenuScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen entered");
}

// ============================================================================
// Lifecycle: Exit
// ============================================================================
void SettingsMenuScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen exiting");
}

// ============================================================================
// Update
// ============================================================================
void SettingsMenuScreen::OnUpdate(float /*dT*/)
{
    // No per-frame logic yet
}

// ============================================================================
// Volume helpers
// ============================================================================
void SettingsMenuScreen::SetVolume(int v)
{
    m_masterVolume = std::clamp(v, 0, 100);
    if (m_onVolumeChanged)
        m_onVolumeChanged(m_masterVolume);
}

// ============================================================================
// Invert X
// ============================================================================
void SettingsMenuScreen::ToggleInvertX()
{
    m_invertX = !m_invertX;
    if (m_onInvertXChanged)
        m_onInvertXChanged(m_invertX);
}

// ============================================================================
// Reset to defaults
// ============================================================================
void SettingsMenuScreen::ResetToDefaults()
{
    SetVolume(75);

    if (m_invertX)
        ToggleInvertX();   // Only toggle if it's currently on, to fire the callback correctly.

    m_difficultyIndex  = 1;   // Normal
    m_dropdownOpen     = false;
    m_scrollY          = 0;
    m_isDraggingScroll = false;
}

// ============================================================================
// Difficulty change (placeholder)
// ============================================================================
void SettingsMenuScreen::DifficultyChange()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "Difficulty changed (placeholder)");
}

// ============================================================================
// Input: Left/Right arrows adjust volume; Up/Down navigate buttons (base).
// ============================================================================
void SettingsMenuScreen::OnInput(ECS::UIInputSystem* inputSystem)
{
    UIScreen::OnInput(inputSystem);   // handles Up/Down/Enter for button nav

    if (!inputSystem)
        return;

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_LEFT))
        SetVolume(m_masterVolume - 5);
    else if (inputSystem->IsKeyPressed(SDL_SCANCODE_RIGHT))
        SetVolume(m_masterVolume + 5);
}

// ============================================================================
// Events: mouse click and drag on slider track.
// ============================================================================
bool SettingsMenuScreen::OnEvent(const SDL_Event& e)
{
    // Mouse wheel scrolls content regardless of initialisation state
    if (e.type == SDL_MOUSEWHEEL)
    {
        m_scrollY -= e.wheel.y * 30;
        return true;
    }

    // Release scrollbar drag
    if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT)
    {
        m_isDraggingScroll = false;
        return false;
    }

    if (m_sliderTrack.w == 0)
        return false;   // Not yet initialized

    auto volFromX = [&](int mx) -> int
    {
        const int clamped = std::clamp(mx, m_sliderTrack.x, m_sliderTrack.x + m_sliderTrack.w);
        return ((clamped - m_sliderTrack.x) * 100) / m_sliderTrack.w;
    };

    auto hitTrack = [&](int mx, int my) -> bool
    {
        const SDL_Rect& t = m_sliderTrack;
        return mx >= t.x && mx <= t.x + t.w && my >= t.y && my <= t.y + t.h;
    };

    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
    {
        // Scrollbar thumb — begin drag
        if (m_scrollThumb.w > 0 &&
            e.button.x >= m_scrollThumb.x && e.button.x <= m_scrollThumb.x + m_scrollThumb.w &&
            e.button.y >= m_scrollThumb.y && e.button.y <= m_scrollThumb.y + m_scrollThumb.h)
        {
            m_isDraggingScroll        = true;
            m_scrollDragAnchorY       = e.button.y;
            m_scrollDragAnchorScrollY = m_scrollY;
            return true;
        }

        if (hitTrack(e.button.x, e.button.y))
        {
            SetVolume(volFromX(e.button.x));
            m_dropdownOpen = false;
            return true;
        }
        // Invert X toggle
        if (m_toggleRect.w > 0)
        {
            const SDL_Rect& t = m_toggleRect;
            if (e.button.x >= t.x && e.button.x <= t.x + t.w &&
                e.button.y >= t.y && e.button.y <= t.y + t.h)
            {
                ToggleInvertX();
                m_dropdownOpen = false;
                return true;
            }
        }
        // Difficulty dropdown
        if (m_dropdownRect.w > 0)
        {
            static constexpr int k_optH    = 36;
            static constexpr int k_numOpts = 4;
            const SDL_Rect& dr = m_dropdownRect;

            // Click on the main bar — toggle open/closed
            if (e.button.x >= dr.x && e.button.x <= dr.x + dr.w &&
                e.button.y >= dr.y && e.button.y <= dr.y + dr.h)
            {
                m_dropdownOpen = !m_dropdownOpen;
                return true;
            }

            // Click on an option while open
            if (m_dropdownOpen)
            {
                for (int i = 0; i < k_numOpts; ++i)
                {
                    const int optY = dr.y + dr.h + i * k_optH;
                    if (e.button.x >= dr.x && e.button.x <= dr.x + dr.w &&
                        e.button.y >= optY  && e.button.y <= optY + k_optH)
                    {
                        m_difficultyIndex = i;
                        m_dropdownOpen    = false;
                        DifficultyChange();
                        return true;
                    }
                }
                // Click outside the open dropdown — close it
                m_dropdownOpen = false;
                return false;
            }
        }
    }
    else if (e.type == SDL_MOUSEMOTION && (e.motion.state & SDL_BUTTON_LMASK))
    {
        // Scrollbar drag
        if (m_isDraggingScroll && m_scrollTrack.h > 0 && m_scrollThumb.h > 0)
        {
            static constexpr int k_contentH = 700;
            const int maxScroll = std::max(1, k_contentH - m_scrollTrack.h);
            const int dy        = e.motion.y - m_scrollDragAnchorY;
            m_scrollY = m_scrollDragAnchorScrollY
                      + (dy * maxScroll) / std::max(1, m_scrollTrack.h - m_scrollThumb.h);
            return true;
        }
        if (hitTrack(e.motion.x, e.motion.y))
        {
            SetVolume(volFromX(e.motion.x));
            return true;
        }
    }

    return false;
}

// ============================================================================
// Render
// ============================================================================
void SettingsMenuScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    // Black background
    SDL_Rect full = { 0, 0, screenW, screenH };
    SDL_Color black = { 0, 0, 0, 255 };
    rendererSystem->DrawFilledRect(full, black);

    // -------------------------------------------------------------------------
    // Lazy init: build Back button once screen size is known
    // -------------------------------------------------------------------------
    if (!m_initialized)
    {
        const int btnW = 130;
        const int btnH = 50;
        const int resetBtnW = 310;
        AddButton(std::make_shared<MenuUIButton>(
            "Reset to Defaults",
            SDL_Rect{ (screenW - resetBtnW) / 2, screenH - 120, resetBtnW, btnH },
            [this]{ ResetToDefaults(); }
        ));
        AddButton(std::make_shared<MenuUIButton>(
            "Back",
            SDL_Rect{ (screenW - btnW) / 2, screenH - 60, btnW, btnH },
            [this]{ if (m_onBack) m_onBack(); }
        ));
        m_initialized = true;
    }

    // -------------------------------------------------------------------------
    // Title
    // -------------------------------------------------------------------------
    SDL_Color titleColor = { 200, 200, 200, 255 };
    SDL_Rect titleRect = { 0, 40, screenW, 60 };
    rendererSystem->DrawTextCentered("title", "Settings", titleRect, titleColor);

    // -------------------------------------------------------------------------
    // Scrollable content zone setup
    // -------------------------------------------------------------------------
    static constexpr int k_contentH = 700;   // virtual height of all scrollable content
    const int viewportTopY = 110;
    const int viewportBotY = screenH - 140;
    const int viewportH    = viewportBotY - viewportTopY;

    const int maxScroll = std::max(0, k_contentH - viewportH);
    m_scrollY = std::clamp(m_scrollY, 0, maxScroll);

    SDL_Renderer* sdl = rendererSystem->GetSDLRenderer();
    SDL_Rect contentClip = { 0, viewportTopY, screenW - 20, viewportH };
    SDL_RenderSetClipRect(sdl, &contentClip);

    // -------------------------------------------------------------------------
    // Controls list
    // -------------------------------------------------------------------------
    struct ControlEntry { const char* action; const char* keys; };
    static constexpr ControlEntry k_controls[] =
    {
        { "Move",   "A / D  or  Left / Right Arrow" },
        { "Attack", "J / X / C / K"                 },
        { "Pause",  "Escape"                        },
        { "Dash",   "Left Shift"                    },
    };

    SDL_Color labelColor  = { 180, 180, 180, 255 };
    SDL_Color valueColor  = { 120, 200, 120, 255 };

    const int rowH      = 50;
    const int startY    = 140 - m_scrollY;
    const int colLabel  = screenW / 2 - 340;
    const int colValue  = screenW / 2 - 40;
    const int colW      = 260;

    for (int i = 0; i < 4; ++i)
    {
        SDL_Rect labelRect = { colLabel, startY + i * rowH, colW, rowH - 8 };
        SDL_Rect valueRect = { colValue, startY + i * rowH, colW + 60, rowH - 8 };
        rendererSystem->DrawTextCentered("default", k_controls[i].action, labelRect, labelColor);
        rendererSystem->DrawTextCentered("default", k_controls[i].keys,   valueRect, valueColor);
    }

    // -------------------------------------------------------------------------
    // Volume slider
    // -------------------------------------------------------------------------
    const int sliderW = 400;
    const int sliderH = 24;
    const int sliderX = (screenW - sliderW) / 2;
    const int sliderY = 370 - m_scrollY;

    // Recompute every frame so OnEvent always has accurate hit-rect coordinates.
    m_sliderTrack = { sliderX, sliderY, sliderW, sliderH };

    // Section label
    SDL_Rect volLabelRect = { sliderX, sliderY - 40, sliderW, 32 };
    rendererSystem->DrawTextCentered("default", "Master Volume", volLabelRect, labelColor);

    // Track background
    rendererSystem->DrawFilledRect(m_sliderTrack, { 60, 60, 60, 255 });

    // Fill bar
    const int fillW = (m_masterVolume * sliderW) / 100;
    if (fillW > 0)
    {
        SDL_Rect fill = { sliderX, sliderY, fillW, sliderH };
        rendererSystem->DrawFilledRect(fill, { 80, 140, 220, 255 });
    }

    // Knob (12px wide, full height)
    const int knobW  = 12;
    const int knobX  = std::max(sliderX, sliderX + fillW - knobW / 2);
    SDL_Rect knob    = { std::min(knobX, sliderX + sliderW - knobW), sliderY, knobW, sliderH };
    rendererSystem->DrawFilledRect(knob, { 220, 220, 255, 255 });

    // Track border
    rendererSystem->DrawRect(m_sliderTrack, { 160, 160, 200, 255 });

    // Value text (e.g. "75") to the right of the track
    const std::string volStr = std::to_string(m_masterVolume);
    SDL_Rect volValRect = { sliderX + sliderW + 14, sliderY, 52, sliderH };
    rendererSystem->DrawTextCentered("times", volStr, volValRect, { 200, 200, 200, 255 });

    // -------------------------------------------------------------------------
    // Invert Y axis toggle
    // -------------------------------------------------------------------------
    const int toggleY    = sliderY + sliderH + 30;
    const int checkSize  = 26;
    const int checkX     = (screenW + 60) / 2;
    const int toggleLblX = checkX - 300;
    const int toggleLblW = 280;

    // Entire clickable row (label + checkbox)
    m_toggleRect = { toggleLblX, toggleY, checkX - toggleLblX + checkSize + 10, checkSize };

    SDL_Rect toggleLabelRect = { toggleLblX, toggleY, toggleLblW, checkSize };
    rendererSystem->DrawTextCentered("default", "Invert X Axis", toggleLabelRect, labelColor);

    // Checkbox background
    SDL_Rect checkBox = { checkX, toggleY, checkSize, checkSize };
    rendererSystem->DrawFilledRect(checkBox, { 40, 40, 40, 255 });
    rendererSystem->DrawRect(checkBox, { 160, 160, 200, 255 });

    // Fill when checked
    if (m_invertX)
    {
        SDL_Rect innerBox = { checkX + 5, toggleY + 5, checkSize - 10, checkSize - 10 };
        rendererSystem->DrawFilledRect(innerBox, { 80, 200, 120, 255 });
    }

    // -------------------------------------------------------------------------
    // Difficulty dropdown
    // -------------------------------------------------------------------------
    static constexpr const char* k_diffLabels[] = { "Easy", "Normal", "Hard", "Nightmare" };
    static constexpr int k_numDiffs = 4;
    static constexpr int k_optH     = 36;

    const int dropW  = 220;
    const int dropBH = 36;
    const int dropX  = (screenW - dropW) / 2;
    const int dropY  = toggleY + checkSize + 60;

    // Store for hit-testing in OnEvent
    m_dropdownRect = { dropX, dropY, dropW, dropBH };

    // Section label
    SDL_Rect diffLabelRect = { dropX - 200, dropY, 150, dropBH };
    rendererSystem->DrawTextCentered("default", "Difficulty", diffLabelRect, labelColor);

    // Main bar (shows selected option)
    rendererSystem->DrawFilledRect(m_dropdownRect, { 50, 50, 70, 255 });
    rendererSystem->DrawRect(m_dropdownRect, { 160, 160, 200, 255 });
    rendererSystem->DrawTextCentered("default",
        k_diffLabels[m_difficultyIndex], m_dropdownRect, { 220, 220, 220, 255 });

    // Arrow indicator on the right side
    SDL_Rect arrowRect = { dropX + dropW - 34, dropY + 4, 28, dropBH - 8 };
    rendererSystem->DrawTextCentered("default", m_dropdownOpen ? "^" : "v",
        arrowRect, { 180, 180, 200, 255 });

    // Option list when open (rendered last so it sits on top)
    if (m_dropdownOpen)
    {
        for (int i = 0; i < k_numDiffs; ++i)
        {
            SDL_Rect optRect = { dropX, dropY + dropBH + i * k_optH, dropW, k_optH };
            const bool isSelected = (i == m_difficultyIndex);
            rendererSystem->DrawFilledRect(optRect, isSelected
                ? SDL_Color{ 70, 100, 160, 255 }
                : SDL_Color{ 35,  35,  50, 255 });
            rendererSystem->DrawRect(optRect, { 120, 120, 160, 255 });
            rendererSystem->DrawTextCentered("default", k_diffLabels[i], optRect,
                { 220, 220, 220, 255 });
        }
    }

    // -------------------------------------------------------------------------
    // End scrollable content
    // -------------------------------------------------------------------------
    SDL_RenderSetClipRect(sdl, nullptr);

    // -------------------------------------------------------------------------
    // Scrollbar
    // -------------------------------------------------------------------------
    if (maxScroll > 0)
    {
        const int trackX  = screenW - 18;
        m_scrollTrack = { trackX, viewportTopY, 12, viewportH };
        rendererSystem->DrawFilledRect(m_scrollTrack, { 40, 40, 40, 255 });
        rendererSystem->DrawRect(m_scrollTrack, { 80, 80, 110, 255 });

        const int thumbH = std::max(20, viewportH * viewportH / k_contentH);
        const int thumbY = viewportTopY + (m_scrollY * (viewportH - thumbH)) / maxScroll;
        m_scrollThumb = { trackX, thumbY, 12, thumbH };
        rendererSystem->DrawFilledRect(m_scrollThumb, { 100, 120, 200, 255 });
    }
    else
    {
        m_scrollTrack = {};
        m_scrollThumb = {};
    }

    // -------------------------------------------------------------------------
    // Back button (pinned)
    // -------------------------------------------------------------------------
    RenderButtons(rendererSystem);
}
