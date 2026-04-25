#pragma once

#include "Game/Debug/IDebugCommandExecutor.h"

#include <deque>
#include <string>
#include <SDL.h>
#include <functional>

namespace Engine
{
    class Renderer;
}

namespace Game
{
    class DebugConsoleUI
    {
    public:
        explicit DebugConsoleUI(IDebugCommandExecutor& commandExecutor, std::function<void(bool)> openStateChanged = nullptr);
        ~DebugConsoleUI();

        bool HandleEvent(const SDL_Event& e);
        // Captures toggle/text/edit/submit input in one place, which keeps the
        // console deterministic and isolated from gameplay systems.

        void Render(Engine::Renderer* renderer) const;
        // Draws the bottom input bar and recent log lines, which fulfills the
        // UI requirement without making the console an ECS system.

        bool IsOpen() const { return m_isOpen; }

        void Close();
        // Explicit close path ensures text input is shut down cleanly, which
        // prevents the console from leaking input capture state.

    public:
        enum class LogType
        {
            Info,
            Warning,
            Error
        };

        struct LogEntry
        {
            LogType     type = LogType::Info;
            std::string text;
        };

        void Toggle();
        void SubmitCurrentCommand();
        void PushLog(LogType type, const std::string& message);

    private:
        IDebugCommandExecutor&  m_commandExecutor;
        bool                    m_isOpen = false;
        std::string             m_inputBuffer;
        std::size_t             m_cursorIndex = 0;
        std::deque<LogEntry>    m_logEntries;
        std::function<void(bool)> m_openStateChanged;

        static constexpr std::size_t kMaxVisibleLogLines = 3;
        static constexpr std::size_t kMaxStoredLogLines  = 32;
        static constexpr const char* kConsoleFontId      = "default";
        // Uses one central font id for all console text, which keeps font usage
        // simple and makes any future font swap a one-line change.
    };
}