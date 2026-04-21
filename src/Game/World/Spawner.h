#pragma once

/**
 * ============================================================================
 * @file Spawner.h
 * @brief Typed spawn request queue for PMMMXX‑encoded entity spawns.
 * ============================================================================
 */

#include "Game/World/SpawnRequest.h"
#include <vector>

namespace Game
{
    class Spawner
    {
    public:
        // Queue a typed spawn request
        void QueueSpawn(int entityId, int level,
                        SpawnSource source,
                        int gridX, int gridY);

        void QueueSpawn(const SpawnRequest& request);

        bool HasPending() const;

        // Returns all pending spawns and clears the queue
        std::vector<SpawnRequest> Consume();
        
        // Clears queued spawn requests without spawning them.
        // This helps stop old enemies/items from appearing after returning to menu.
        void Clear();

    private:
        std::vector<SpawnRequest> m_queue;
    };
} // namespace Game
