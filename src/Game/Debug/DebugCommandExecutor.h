#pragma once

#include "Game/Debug/IDebugCommandExecutor.h"
#include <functional>
#include <string>

namespace Game
{
    class DebugCommandExecutor final : public IDebugCommandExecutor
    {
    public:
        DebugCommandResult Execute(const std::string& commandText) override;
        // Central command parser/executor, which keeps all command behavior
        // in one place and prevents the UI from modifying game state directly.
            using SpawnHandler =
            std::function<DebugCommandResult(const std::string& entityType,
                                             int count,
                                             int level)>;

        void SetSpawnHandler(SpawnHandler handler);
        // WHAT: Lets GameControlLoop provide the real spawn path.
        // WHY: Keeps DebugCommandExecutor from directly touching ECS or world systems.
        private:
        SpawnHandler m_spawnHandler;
    };
}