#include "DropSystem.h"

#include "Game/World/Spawner.h"
#include "Game/World/SpawnRequest.h"
#include "Game/World/Random.h"
#include "Game/System/TreasureRegistry.h"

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

                const auto* drops = Game::TreasureRegistry::GetDropsFor(enemy.baseType);
                if (!drops)
                {
                    health.justDied = false;
                    return;
                }
                
                for (const auto& drop : *drops)
                {
                    if (!Random::Chance(drop.chance))
                        continue;
                
                    const int quantity =
                        Random::Int(drop.minQuantity, drop.maxQuantity);
                
                    Game::SpawnRequest req{};
                    req.entityId = drop.entityId;
                    req.level = drop.entityId % 100;
                    req.source = Game::SpawnSource::Direct;
                
                    req.useWorldPosition = true;
                    req.worldX = tr.x + drop.offsetX;
                    req.worldY = tr.y + drop.offsetY;
                
                    // quantity override comes next step
                    // req.quantityOverride = quantity;
                    (void)quantity;
                
                    m_spawner->QueueSpawn(req);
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