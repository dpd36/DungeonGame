#include "Game/World/Chunk.h"

#include <iostream>

namespace Game
{
    void Chunk::PrintDebug() const
    {
        std::cout << "Chunk: " << id
                << " (" << width << "x" << height << ") @ (" << worldX << "," << worldY << ")\n";

        std::cout << "Exits: L=" << hasLeftExit << " R=" << hasRightExit
                << " T=" << hasTopExit << " B=" << hasBottomExit << "\n";

        std::cout << "Playable: " << (isPlayable ? "Yes" : "No")
                << " | Difficulty: " << (difficultyRating ? std::to_string(*difficultyRating) : "?")
                << " | Biome: " << biome << "\n";

        std::cout << "Tiles (first 5 rows):\n";
        for (int y = 0; y < std::min(5, height); ++y) {
            std::cout << "  ";
            for (int x = 0; x < width; ++x) {
                std::cout << tiles[y][x] << " ";
            }
            std::cout << "\n";
        }
        std::cout << std::endl;
    }
} // namespace Game