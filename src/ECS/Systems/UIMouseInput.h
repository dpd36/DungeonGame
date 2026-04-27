#pragma once

#include <SDL2/SDL.h>

namespace ECS
{
    // ========================================================================
    //  UIMouseInput
    // ------------------------------------------------------------------------
    //  Single Responsibility: tracks per-frame mouse state for UI layers.
    //
    //  Captures mouse position and left-button edge transitions (press /
    //  held / release) using a prev-frame snapshot pattern that mirrors
    //  UIInputSystem's keyboard approach.
    //
    //  Open/Closed: UIScreen and UIButtonMouseHandler consume this class
    //  without any modification to UIInputSystem or existing keyboard logic.
    //
    //  Usage (GameControlLoop, once per frame):
    //      uiMouseInput.BeginFrame();   // snapshot prev state
    //      ...SDL_PollEvent loop...
    //      uiMouseInput.Update();       // read current SDL mouse state
    //
    //  Usage (UIScreen / UIButtonMouseHandler):
    //      mouse.GetX(), mouse.GetY()
    //      mouse.IsLeftPressed()   — true only on the frame the button went down
    //      mouse.IsLeftHeld()      — true while button is down
    //      mouse.IsLeftReleased()  — true only on the frame the button went up
    // ========================================================================
    class UIMouseInput
    {
    public:
        // Call once per frame BEFORE SDL_PollEvent to snapshot the previous state.
        void BeginFrame();

        // Call once per frame AFTER SDL_PollEvent to read the current state.
        void Update();

        // Current cursor position in window pixels.
        int GetX() const { return m_x; }
        int GetY() const { return m_y; }

        // Left mouse button edge detection.
        bool IsLeftPressed()  const;   // True only on the frame it was pressed
        bool IsLeftHeld()     const;   // True while the button is held
        bool IsLeftReleased() const;   // True only on the frame it was released

    private:
        int  m_x            = 0;
        int  m_y            = 0;
        bool m_leftHeld     = false;
        bool m_prevLeftHeld = false;
    };

} // namespace ECS
