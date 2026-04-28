#include "Game/UI/DebugConsoleUI.h"

#include "Engine/Rendering/Renderer.h"
#include "Engine/Rendering/FontSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include <algorithm>
#include <utility>
#include <sstream>
namespace
{
    static SDL_Color ToColor(Game::DebugConsoleUI::LogType type)
    {
        switch (type)
        {
            case Game::DebugConsoleUI::LogType::Info:    return SDL_Color{210, 210, 210, 255};
            case Game::DebugConsoleUI::LogType::Warning: return SDL_Color{255, 220, 120, 255};
            case Game::DebugConsoleUI::LogType::Error:   return SDL_Color{255, 120, 120, 255};
        }

        return SDL_Color{210, 210, 210, 255};
    }

    static void DrawTextLine(Engine::FontSystem& fontSystem,
                             SDL_Renderer* sdlRenderer,
                             const std::string& fontId,
                             const std::string& text,
                             int x,
                             int y,
                             SDL_Color color)
    {
        SDL_Texture* texture = fontSystem.RenderTextToTexture(fontId, text, color);
        if (!texture)
            return;

        int w = 0;
        int h = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &w, &h);

        SDL_Rect dst{ x, y, w, h };
        SDL_RenderCopy(sdlRenderer, texture, nullptr, &dst);
        SDL_DestroyTexture(texture);
    }
}

namespace Game
{
    DebugConsoleUI::DebugConsoleUI(IDebugCommandExecutor& commandExecutor,
    std::function<void(bool)> openStateChanged)
        : m_commandExecutor(commandExecutor),
         m_openStateChanged(std::move(openStateChanged))
    {
    }

    DebugConsoleUI::~DebugConsoleUI()
    {
        Close();
    }

    void DebugConsoleUI::Toggle()
    {
        m_isOpen = !m_isOpen;

        if (m_isOpen)
        {
            SDL_StartTextInput();
            PushLog(LogType::Info, "Console opened. Type 'help' for commands.");
            // Starts SDL text input only while the console is open, which keeps
            // text entry deterministic and prevents gameplay from reading text.
        }
        else
        {
            SDL_StopTextInput();
            // Stops SDL text capture immediately on close, which restores normal
            // input behavior and prevents accidental hidden text input.
        }
        if (m_openStateChanged)
        {
             m_openStateChanged(m_isOpen);
        }
    }

    void DebugConsoleUI::Close()
    {
        if (!m_isOpen)
            return;

        m_isOpen = false;
        SDL_StopTextInput();
        // Provides a safe forced-close path, which keeps console state valid
        // during shutdown or future mode transitions.
        if (m_openStateChanged)
        {
            m_openStateChanged(false);
        }
    }

    void DebugConsoleUI::PushLog(LogType type, const std::string& message)
    {
        if (message.empty())
            return;

        std::istringstream stream(message);
        std::string line;

        while (std::getline(stream, line))
        {
         m_logEntries.push_back({ type, line });
        }

        while (m_logEntries.size() > kMaxStoredLogLines)
            m_logEntries.pop_front();

        switch (type)
        {
            case LogType::Info:
                Game::DebugOverlay::Get().LogInfo("DebugConsole", message);
                break;
            case LogType::Warning:
                Game::DebugOverlay::Get().LogWarning("DebugConsole", message);
                break;
            case LogType::Error:
                Game::DebugOverlay::Get().LogError("DebugConsole", message);
                break;
        }
        // Mirrors console feedback into the existing debug overlay log path,
        // which keeps debug messaging consistent with the rest of the project.
    }

    void DebugConsoleUI::SubmitCurrentCommand()
    {
        const std::string command = m_inputBuffer;

        m_inputBuffer.clear();
        m_cursorIndex = 0;
        // Clears the input buffer after submit, which matches the task’s
        // required post-submit behavior and avoids duplicate re-submission.

        if (command.empty())
        {
            PushLog(LogType::Warning, "No command entered.");
            return;
        }

        const DebugCommandResult result = m_commandExecutor.Execute(command);

        if (result.message == "__CLEAR_CONSOLE_LOG__")
        {
            m_logEntries.clear();
            PushLog(LogType::Info, "Console log cleared.");
            return;
        }

        PushLog(result.success ? LogType::Info : LogType::Error, result.message);
        // Displays success/error feedback immediately in the console log, which
        // satisfies the required command confirmation/error output behavior.
    }

    bool DebugConsoleUI::HandleEvent(const SDL_Event& e)
    {
        if (e.type == SDL_KEYDOWN &&
            e.key.repeat == 0 &&
            (e.key.keysym.sym == SDLK_BACKQUOTE || e.key.keysym.sym == SDLK_F1))
        {
            Toggle();
            return true;
            // Handles the standard console hotkey in one place, which keeps the
            // overlay toggle deterministic and independent of gameplay code.
        }

        if (!m_isOpen)
            return false;

        if (e.type == SDL_TEXTINPUT)
        {
            m_inputBuffer.insert(m_cursorIndex, e.text.text);
            m_cursorIndex += SDL_strlen(e.text.text);
            
            return true;
            // Inserts SDL text input instead of polling keys, which gives
            // framerate-independent character entry and proper text handling.
        }

        if (e.type == SDL_KEYDOWN)
        {
            switch (e.key.keysym.sym)
            {
                case SDLK_BACKSPACE:
                    if (m_cursorIndex > 0)
                    {
                        m_inputBuffer.erase(m_cursorIndex - 1, 1);
                        --m_cursorIndex;
                    }
                    return true;
                    // Removes one character to the left of the cursor, which
                    // provides the expected single-line editing behavior.

                case SDLK_DELETE:
                    if (m_cursorIndex < m_inputBuffer.size())
                    {
                        m_inputBuffer.erase(m_cursorIndex, 1);
                    }
                    return true;
                    // Supports forward delete while preserving cursor position,
                    // which keeps editing behavior predictable and familiar.

                case SDLK_LEFT:
                    if (m_cursorIndex > 0)
                        --m_cursorIndex;
                    return true;
                    // Moves the caret left without touching command state,
                    // which supports optional cursor navigation cleanly.

                case SDLK_RIGHT:
                    if (m_cursorIndex < m_inputBuffer.size())
                        ++m_cursorIndex;
                    return true;
                    // Moves the caret right deterministically, which improves
                    // command editing without adding complex text selection logic.

                case SDLK_HOME:
                    m_cursorIndex = 0;
                    return true;
                    // Jumps to the start of the line, which makes editing long
                    // commands easier while keeping the implementation simple.

                case SDLK_END:
                    m_cursorIndex = m_inputBuffer.size();
                    return true;
                    // Jumps to the end of the line, which complements Home and
                    // improves usability without extra architectural cost.

                case SDLK_RETURN:
                case SDLK_KP_ENTER:
                    SubmitCurrentCommand();
                    return true;
                    // Submits the full command only on Enter, which preserves
                    // deterministic command execution boundaries.

                case SDLK_ESCAPE:
                    return true;
                    // Swallows ESC while console is open, which prevents the
                    // pause menu or other UI from reacting to console typing.

                default:
                    return true;
                    // Consumes all keyboard events while open, which guarantees
                    // gameplay input is blocked during console use.
            }
        }

        return true;
        // Consumes all remaining events while open, which ensures the console
        // exclusively owns input during active text entry.
    }

    void DebugConsoleUI::Render(Engine::Renderer* renderer) const
    {
        if (!m_isOpen || !renderer)
            return;

        SDL_Renderer* sdlRenderer = renderer->GetSDLRenderer();
        if (!sdlRenderer)
            return;

        Engine::FontSystem& fontSystem = renderer->GetFontSystem();

        const int logicalW = renderer->GetLogicalWidth();
        const int logicalH = renderer->GetLogicalHeight();

        const int padding        = 8;
        const int inputBarHeight = 36;
        const int logAreaHeight  = 220;
        const int totalHeight    = inputBarHeight + logAreaHeight + (padding * 2);

        const SDL_Rect backgroundRect
        {
            0,
            logicalH - totalHeight,
            logicalW,
            totalHeight
        };

        const SDL_Rect logRect
        {
            padding,
            backgroundRect.y + padding,
            logicalW - (padding * 2),
            logAreaHeight
        };

        const SDL_Rect inputRect
        {
            padding,
            logRect.y + logRect.h + 4,
            logicalW - (padding * 2),
            inputBarHeight
        };

        SDL_SetRenderDrawBlendMode(sdlRenderer, SDL_BLENDMODE_BLEND);

        SDL_SetRenderDrawColor(sdlRenderer, 0, 0, 0, 180);
        SDL_RenderFillRect(sdlRenderer, &backgroundRect);
        // Draws a semi-transparent background bar, which keeps the console
        // readable while remaining visually unobtrusive over gameplay.

        SDL_SetRenderDrawColor(sdlRenderer, 255, 255, 255, 50);
        SDL_RenderDrawRect(sdlRenderer, &inputRect);
        // Outlines the input area clearly, which improves usability without
        // introducing a larger themed UI system.

        const int lineHeight = 22;
        const std::size_t maxLinesThatFit = logRect.h / lineHeight;

        const std::size_t visibleCount =
        std::min<std::size_t>(maxLinesThatFit, m_logEntries.size());

        const std::size_t firstVisibleIndex =
            (m_logEntries.size() > visibleCount)
                ? (m_logEntries.size() - visibleCount)
                : 0;

        int logY = logRect.y;
        for (std::size_t i = firstVisibleIndex; i < m_logEntries.size(); ++i)
        {
            const LogEntry& entry = m_logEntries[i];
            DrawTextLine(fontSystem,
                         sdlRenderer,
                         kConsoleFontId,
                         entry.text,
                         logRect.x,
                         logY,
                         ToColor(entry.type));
            logY += lineHeight;
        }

        const std::string promptText = "> " + m_inputBuffer;
        DrawTextLine(fontSystem,
                     sdlRenderer,
                     kConsoleFontId,
                     promptText,
                     inputRect.x + 6,
                     inputRect.y + 6,
                     SDL_Color{255, 255, 255, 255});
        // Renders the current command buffer inside the bottom bar, which is
        // the main visible interaction surface required by the task.

        const std::string textBeforeCursor =
            "> " + m_inputBuffer.substr(0, m_cursorIndex);

        const SDL_Point textSize =
            fontSystem.MeasureText(kConsoleFontId, textBeforeCursor);

        const SDL_Rect cursorRect
        {
            inputRect.x + 6 + textSize.x,
            inputRect.y + 5,
            2,
            inputRect.h - 10
        };

        SDL_SetRenderDrawColor(sdlRenderer, 255, 255, 255, 220);
        SDL_RenderFillRect(sdlRenderer, &cursorRect);
        // Draws a visible caret at the logical cursor index, which makes text
        // editing predictable and satisfies the cursor indicator requirement.
    }
}