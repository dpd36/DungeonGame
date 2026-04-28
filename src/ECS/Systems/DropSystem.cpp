#include "DropSystem.h"

#include "Game/World/Spawner.h"
#include "Game/World/SpawnRequest.h"
#include "Game/World/Random.h"

#include "Engine/Core/Logging/Log.h"

/**
 * ============================================================================
 * @file DropSystem.cpp
 * @brief Queues loot pickup spawns from enemy death events.
 * ============================================================================
 */

namespace ECS
{
    namespace
    {
        constexpr int GOLD_ENTITY_ID   = 2010000;
        constexpr int POTION_ENTITY_ID = 2010001;

        constexpr float GOLD_OFFSET_X   = -14.0f;
        constexpr float POTION_OFFSET_X =  14.0f;
        constexpr float DROP_OFFSET_Y   = -4.0f;
    }

    void DropSystem::Update(EntityRegistry& registry,
                            ComponentManager& components,
                            float /*dt*/)
    {
        if (!m_spawner)
            return;

        components.ForEach<EnemyTag>(
            [&](Entity e, EnemyTag& enemy)
            {
                if (!registry.IsAlive(e))
                    return;

                if (!components.Has<HealthComponent>(e) ||
                    !components.Has<TransformComponent>(e))
                {
                    return;
                }

                auto& health = components.Get<HealthComponent>(e);

                if (!health.justDied)
                    return;

                const auto& tr = components.Get<TransformComponent>(e);

                // ------------------------------------------------------------
                // V1 loot rules.
                //
                // Later this should move to TreasureRegistry.json.
                // For now, this proves the full death → drop → pickup loop.
                // ------------------------------------------------------------
                if (enemy.baseType == "Goblin")
                {
                    QueueGoldDrop(tr.x + GOLD_OFFSET_X,
                                  tr.y + DROP_OFFSET_Y,
                                  Random::Int(3, 8));

                    if (Random::Chance(0.20f))
                    {
                        QueuePotionDrop(tr.x + POTION_OFFSET_X,
                                        tr.y + DROP_OFFSET_Y);
                    }
                }
                else if (enemy.baseType == "Skeleton")
                {
                    QueueGoldDrop(tr.x + GOLD_OFFSET_X,
                                  tr.y + DROP_OFFSET_Y,
                                  Random::Int(5, 12));

                    if (Random::Chance(0.10f))
                    {
                        QueuePotionDrop(tr.x + POTION_OFFSET_X,
                                        tr.y + DROP_OFFSET_Y);
                    }
                }
                else
                {
                    QueueGoldDrop(tr.x + GOLD_OFFSET_X,
                                  tr.y + DROP_OFFSET_Y,
                                  Random::Int(1, 4));
                }

                health.justDied = false;

                Log::Info("drop",
                          "Processed loot drops for enemy %d type=%s",
                          e.id,
                          enemy.baseType.c_str());
            }
        );
    }

    void DropSystem::QueueGoldDrop(float x, float y, int quantity) const
    {
        Game::SpawnRequest req{};
        req.entityId = GOLD_ENTITY_ID;
        req.level = GOLD_ENTITY_ID % 100;
        req.source = Game::SpawnSource::Direct;

        req.useWorldPosition = true;
        req.worldX = x;
        req.worldY = y;

        m_spawner->QueueSpawn(req);

        // Quantity is currently controlled by the pickup JSON.
        // Next pass can add quantity override support to SpawnRequest/Pickup.
        (void)quantity;
    }

    void DropSystem::QueuePotionDrop(float x, float y) const
    {
        Game::SpawnRequest req{};
        req.entityId = POTION_ENTITY_ID;
        req.level = POTION_ENTITY_ID % 100;
        req.source = Game::SpawnSource::Direct;

        req.useWorldPosition = true;
        req.worldX = x;
        req.worldY = y;

        m_spawner->QueueSpawn(req);
    }
}