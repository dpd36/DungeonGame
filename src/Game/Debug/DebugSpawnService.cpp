#include "Game/Debug/DebugSpawnService.h"

#include "Game/World/SpawnRequest.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"

#include <algorithm>

namespace Game
{
    DebugSpawnService::DebugSpawnService(Tilemap& tilemap,
                                         ECS::ComponentManager& components,
                                         Spawner& spawner,
                                         SystemLoader& systemLoader)
        : m_tilemap(tilemap)
        , m_components(components)
        , m_spawner(spawner)
        , m_systemLoader(systemLoader)
    {
    }

    DebugCommandResult DebugSpawnService::Spawn(const std::string& entityType,
                                                int count,
                                                int level)
    {
        const auto* entry = m_systemLoader.GetEntityDataIndex().Get(entityType);

        if (!entry)
        {
            return { false, "Error: Unknown entity type '" + entityType + "'." };
        }

        bool foundPlayer = false;
        float playerX = 0.0f;
        float playerY = 0.0f;

        m_components.ForEach<ECS::PlayerTag>(
            [&](ECS::Entity e, ECS::PlayerTag&)
            {
                if (foundPlayer)
                    return;

                if (!m_components.Has<ECS::TransformComponent>(e))
                    return;

                const auto& transform = m_components.Get<ECS::TransformComponent>(e);

                playerX = transform.x;
                playerY = transform.y;
                foundPlayer = true;
            }
        );

        if (!foundPlayer)
        {
            return { false, "Error: Cannot spawn because no player position was found." };
        }

        const int tileW = m_tilemap.GetTileWidth();
        const int tileH = m_tilemap.GetTileHeight();

        if (tileW <= 0 || tileH <= 0 ||
            m_tilemap.GetWidth() <= 0 || m_tilemap.GetHeight() <= 0)
        {
            return { false, "Error: Cannot spawn because world bounds are invalid." };
        }

        const int baseGridX = static_cast<int>(playerX) / tileW;
        const int baseGridY = static_cast<int>(playerY) / tileH;

        if (!m_tilemap.IsInBounds(baseGridX, baseGridY))
        {
            return {
                false,
                "Error: Spawn position (" +
                std::to_string(baseGridX) + "," +
                std::to_string(baseGridY) +
                ") is outside world bounds."
            };
        }

        for (int i = 0; i < count; ++i)
        {
            const int offsetX = i % 5;
            const int offsetY = i / 5;

            const int spawnX = std::max(0, std::min(baseGridX + offsetX, m_tilemap.GetWidth() - 1));
            const int spawnY = std::max(0, std::min(baseGridY + offsetY, m_tilemap.GetHeight() - 1));

            SpawnRequest request;
            request.entityId = entry->id;
            request.level = level;
            request.gridX = spawnX;
            request.gridY = spawnY;
            request.source = SpawnSource::Direct;

            m_spawner.QueueSpawn(request);
        }

        return {
            true,
            "Spawned " + std::to_string(count) + " " + entityType +
            "(s) near (" + std::to_string(baseGridX) + "," +
            std::to_string(baseGridY) + ") with level " +
            std::to_string(level) + "."
        };
    }
}