/**
 * @file ChestSystem.cpp
 * @brief Drives chest state (Closed → Opening → Opened) and loot drops.
 */

#include "ChestSystem.h"

#include "ECS/Components/ChestComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/DamageEventComponent.h"
#include "ECS/Components/PlayerTag.h"

#include "Game/World/Spawner.h"
#include "Game/World/SpawnRequest.h"
#include "Engine/Core/Logging/Log.h"

namespace ECS
{
    namespace
    {
        constexpr int GOLD_ENTITY_ID   = 2010000;
        constexpr int POTION_ENTITY_ID = 2010001;
    }

    void ChestSystem::Update(EntityRegistry& /*registry*/,
                             ComponentManager& components,
                             float /*dt*/)
    {
        // ----------------------------------------------------------------
        // Pass 1: Closed chest hit → begin Opening
        // ----------------------------------------------------------------
        components.ForEach<ChestComponent>(
            [&](Entity e, ChestComponent& chest)
            {
                if (chest.state != ChestState::Closed)
                    return;

                if (!components.Has<DamageEventComponent>(e))
                    return;

                const auto& dmg = components.Get<DamageEventComponent>(e);
                if (!components.Has<PlayerTag>(dmg.source))
                {
                    // Ignore non-player hits, but still consume the one-frame
                    // event so this static actor does not feed DamageSystem.
                    components.Remove<DamageEventComponent>(e);
                    return;
                }

                // Consume the damage event (prevent DamageSystem from
                // applying death logic to a static object).
                components.Remove<DamageEventComponent>(e);

                chest.state = ChestState::Opening;

                if (components.Has<SpriteComponent>(e))
                {
                    auto& sprite            = components.Get<SpriteComponent>(e);
                    sprite.currentAnimation = "chest_opening";
                    sprite.currentFrame     = 0;
                    sprite.frameTimer       = 0.0f;
                }

                Log::Info("chest", "Chest %d hit — opening", e.id);
            }
        );

        // ----------------------------------------------------------------
        // Pass 2: Opening animation finished → drop loot, transition Opened
        // ----------------------------------------------------------------
        components.ForEach<ChestComponent>(
            [&](Entity e, ChestComponent& chest)
            {
                if (chest.state != ChestState::Opening)
                    return;

                if (chest.lootDropped)
                    return;

                if (!components.Has<SpriteComponent>(e))
                    return;

                const auto& sprite = components.Get<SpriteComponent>(e);

                if (sprite.currentAnimation != "chest_opening")
                    return;

                const auto* sheet = sprite.sheet;
                if (!sheet || sheet->frames.empty())
                    return;

                // Non-looping animation has reached its last frame
                const bool animDone =
                    !sheet->loop &&
                    sprite.currentFrame >= static_cast<int>(sheet->frames.size()) - 1;

                if (!animDone)
                    return;

                // ── Transition to Opened ──────────────────────────────
                chest.lootDropped = true;
                chest.state       = ChestState::Opened;

                auto& spriteW            = components.Get<SpriteComponent>(e);
                spriteW.currentAnimation = "chest_opened";
                spriteW.currentFrame     = 0;
                spriteW.frameTimer       = 0.0f;

                // ── Spawn loot ────────────────────────────────────────
                if (components.Has<TransformComponent>(e))
                {
                    const auto& tr = components.Get<TransformComponent>(e);
                    DropLoot(tr.x, tr.y);
                }

                Log::Info("chest", "Chest %d opened — loot queued", e.id);
            }
        );
    }

    void ChestSystem::DropLoot(float x, float y) const
    {
        if (!m_spawner)
            return;

        // 3 small gold piles spread horizontally
        for (int i = 0; i < 3; ++i)
        {
            Game::SpawnRequest req{};
            req.entityId               = GOLD_ENTITY_ID;
            req.level                  = 0;
            req.source                 = Game::SpawnSource::Direct;
            req.useWorldPosition       = true;
            req.worldX                 = x + (i - 1) * 28.0f;
            req.worldY                 = y;
            req.pickupQuantityOverride = 1;
            m_spawner->QueueSpawn(req);
        }

        // 2 small healing potions flanking the gold
        const float potionOffsets[2] = { -52.0f, 52.0f };
        for (int i = 0; i < 2; ++i)
        {
            Game::SpawnRequest req{};
            req.entityId               = POTION_ENTITY_ID;
            req.level                  = 1;
            req.source                 = Game::SpawnSource::Direct;
            req.useWorldPosition       = true;
            req.worldX                 = x + potionOffsets[i];
            req.worldY                 = y;
            req.pickupQuantityOverride = 1;
            m_spawner->QueueSpawn(req);
        }
    }
}
