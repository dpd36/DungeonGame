#include "Spawner.h"
#include "Game/World/SpawnRequest.h"

namespace Game
{
    void Spawner::QueueSpawn(int entityId, int level,
                             SpawnSource source,
                             int gridX, int gridY)
    {
        SpawnRequest req;
        req.entityId = entityId;
        req.level    = level;
        req.source   = source;
        req.gridX    = gridX;
        req.gridY    = gridY;

        m_queue.push_back(req);
    }

    void Spawner::QueueSpawn(const SpawnRequest& request)
    {
        m_queue.push_back(request);
    }

    bool Spawner::HasPending() const
    {
        return !m_queue.empty();
    }

    std::vector<SpawnRequest> Spawner::Consume()
    {
        std::vector<SpawnRequest> out = m_queue;
        m_queue.clear();
        return out;
    }
        void Spawner::Clear()
    {
        // This removes any pending spawn jobs.
        // It helps make sure the next world starts clean.
        m_queue.clear();
    }
   
} // namespace Game
