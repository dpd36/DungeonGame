#pragma once

#include <string>
#include <vector>

namespace Game
{
    /**
     * Stores the player-selected settings for creating a new world.
     * Shared by SystemLoader, ScreenNewGameWorld, GameLoader, and future save metadata.
     */
    struct NewGameOptions
    {
        std::vector<std::string> biomes = { "Forest" };
        std::string playerType = "Knight";
        std::string difficulty = "Normal";
        std::string worldSize = "Medium";
        int seed = 0; // 0 means auto-generate seed.
    };
}