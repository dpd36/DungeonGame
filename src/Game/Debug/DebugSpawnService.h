#pragma once

#include "Game/Debug/IDebugCommandExecutor.h"
#include "Game/World/Tilemap.h"
#include "Game/World/Spawner.h"
#include "Game/System/SystemLoader/SystemLoader.h"
#include "ECS/ComponentManager.h"
#include <string>

namespace Game
{
    class DebugSpawnService
    {
    public:
        DebugSpawnService(Tilemap& tilemap,ECS::ComponentManager& components,
                          Spawner& spawner,
                          SystemLoader& systemLoader);

        DebugCommandResult Spawn(const std::string& entityType,
                                 int count,
                                 int level);

    private:
        Tilemap& m_tilemap;
        ECS::ComponentManager& m_components;
        Spawner& m_spawner;
        SystemLoader& m_systemLoader;
    };
}