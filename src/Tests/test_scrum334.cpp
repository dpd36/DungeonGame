#include <gtest/gtest.h>
#include "Game/World/EntityLoader.h"
#include "ECS/Entity.h"
#include "ECS/Components/HealthComponent.h"
#include "Game/World/SpawnConductor.h"
#include "Game/World/Spawner.h"
#include "Game/World/WorldGrid.h"

// -----------------------------------------------------------------------------
// Test 1 — EntityLoader creates entities deterministically
// -----------------------------------------------------------------------------
TEST(EntityLoaderTests, LoadsHealthComponentDeterministically)
{
    ECS::EntityRegistry registry;
    ECS::ComponentManager components;
    Game::TextureManager textureManager;

    Game::EntityLoader loader(registry, components, textureManager);

    nlohmann::json prefab = {
        {"components", {
            {"Health", {
                {"maxHP", 10},
                {"current", 10},
                {"alive", true}
            }}
        }}
    };

    ECS::Entity e1 = registry.Create();
    ECS::Entity e2 = registry.Create();

    loader.LoadInto(e1, prefab);
    loader.LoadInto(e2, prefab);

    auto& h1 = components.Get<ECS::HealthComponent>(e1);
    auto& h2 = components.Get<ECS::HealthComponent>(e2);

    EXPECT_EQ(h1.maxHP, 10);
    EXPECT_EQ(h1.current, 10);
    EXPECT_TRUE(h1.alive);

    EXPECT_EQ(h2.maxHP, 10);
    EXPECT_EQ(h2.current, 10);
    EXPECT_TRUE(h2.alive);

    EXPECT_NE(e1.id, e2.id);
}


// -----------------------------------------------------------------------------
// Test 2 — EntityRegistry allocates entity IDs sequentially
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Test 2 — EntityRegistry allocates entity IDs sequentially
// -----------------------------------------------------------------------------
TEST(EntityRegistryTests, AllocatesEntityIdsSequentially)
{
    ECS::EntityRegistry registry;

    ECS::Entity e1 = registry.Create();
    ECS::Entity e2 = registry.Create();
    ECS::Entity e3 = registry.Create();

    // IDs must start at 1 and increment by 1
    EXPECT_EQ(e1.id, 1);
    EXPECT_EQ(e2.id, 2);
    EXPECT_EQ(e3.id, 3);
}




// -----------------------------------------------------------------------------
// Test 3 — WorldGrid blocked/unblocked logic
// -----------------------------------------------------------------------------
#include <gtest/gtest.h>
#include "Game/World/WorldGrid.h"

TEST(WorldGridTests, InitializesChunkCountsAndWorldDimensions)
{
    Game::WorldGrid grid;

    // 2 chunks wide, 3 chunks tall, each chunk 64x32 pixels
    grid.Initialize(2, 3, 64, 32);

    EXPECT_EQ(grid.GetChunkCountX(), 2);
    EXPECT_EQ(grid.GetChunkCountY(), 3);

    EXPECT_EQ(grid.GetWorldWidthPx(),  2 * 64);
    EXPECT_EQ(grid.GetWorldHeightPx(), 3 * 32);
}


