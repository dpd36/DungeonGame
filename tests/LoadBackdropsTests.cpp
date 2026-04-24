#include <gtest/gtest.h>

#include "Engine/Resources/BackdropRegistry.h"
#include "Engine/Resources/BackdropDefinition.h"

TEST(BackdropRegistryTests, RejectsEmptyStack)
{
    Game::BackdropStackDefinition stack;
    stack.id = 990002;
    stack.name = "empty_stack";

    EXPECT_FALSE(Game::BackdropRegistry::Register(stack));
}

TEST(BackdropRegistryTests, RejectsInvalidId)
{
    Game::BackdropStackDefinition stack;
    stack.id = 0;
    stack.name = "invalid_stack";

    Game::BackdropLayerDefinition layer;
    layer.textureId = "test_texture.png";
    layer.mode = Game::BackdropRenderMode::Cover;

    stack.layers.push_back(layer);

    EXPECT_FALSE(Game::BackdropRegistry::Register(stack));
}