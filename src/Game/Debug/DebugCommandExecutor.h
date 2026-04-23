#pragma once

#include "Game/Debug/IDebugCommandExecutor.h"

namespace Game
{
    class DebugCommandExecutor final : public IDebugCommandExecutor
    {
    public:
        DebugCommandResult Execute(const std::string& commandText) override;
        // Central command parser/executor, which keeps all command behavior
        // in one place and prevents the UI from modifying game state directly.
    };
}