#include <gtest/gtest.h>

#include "Engine/Resources/BackdropRegistry.h"
#include "Engine/Resources/BackdropDefinition.h"

TEST(BackdropRegistryTests, RegistersAndReturnsLayeredStack)
{
    Game::BackdropStackDefinition stack;
    stack.id = 990001;
    stack.name = "test_stack_01";
    stack.description = "Unit test stack";

    Game::BackdropLayerDefinition bgLayer;
    bgLayer.textureId = "src/Assets/Sprites/Backgrounds/test_bg.png";
    bgLayer.mode = Game::BackdropRenderMode::Cover;
    bgLayer.parallaxX = 0.02f;
    bgLayer.parallaxY = 0.01f;
    bgLayer.overscan = 1.15f;

    Game::BackdropLayerDefinition nearLayer;
    nearLayer.textureId = "src/Assets/Sprites/Backgrounds/test_near.png";
    nearLayer.mode = Game::BackdropRenderMode::TileX;
    nearLayer.parallaxX = 0.55f;
    nearLayer.parallaxY = 0.18f;
    nearLayer.overscan = 1.0f;

    stack.layers.push_back(bgLayer);
    stack.layers.push_back(nearLayer);

    ASSERT_TRUE(Game::BackdropRegistry::Register(stack));

    const auto& result = Game::BackdropRegistry::Get(990001);

    EXPECT_EQ(result.id, 990001);
    EXPECT_EQ(result.name, "test_stack_01");
    EXPECT_EQ(result.description, "Unit test stack");

    ASSERT_EQ(result.layers.size(), 2);

    EXPECT_EQ(result.layers[0].textureId, "src/Assets/Sprites/Backgrounds/test_bg.png");
    EXPECT_EQ(result.layers[0].mode, Game::BackdropRenderMode::Cover);
    EXPECT_FLOAT_EQ(result.layers[0].parallaxX, 0.02f);
    EXPECT_FLOAT_EQ(result.layers[0].parallaxY, 0.01f);
    EXPECT_FLOAT_EQ(result.layers[0].overscan, 1.15f);

    EXPECT_EQ(result.layers[1].textureId, "src/Assets/Sprites/Backgrounds/test_near.png");
    EXPECT_EQ(result.layers[1].mode, Game::BackdropRenderMode::TileX);
    EXPECT_FLOAT_EQ(result.layers[1].parallaxX, 0.55f);
    EXPECT_FLOAT_EQ(result.layers[1].parallaxY, 0.18f);
}