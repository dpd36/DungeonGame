#pragma once

#include <string>

namespace Game
{
    struct DebugCommandResult
    {
        bool        success = false;
        std::string message;
    };

    class IDebugCommandExecutor
    {
    public:
        virtual ~IDebugCommandExecutor() = default;

        virtual DebugCommandResult Execute(const std::string& commandText) = 0;
        // Executes a parsed debug command through an abstraction, which keeps
        // the console UI decoupled from gameplay/debug implementation details.
    };
}