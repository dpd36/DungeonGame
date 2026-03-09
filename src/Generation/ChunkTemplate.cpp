/**
 * ChunkTemplate.cpp
 * ------------------
 * This file implements optional helper functionality for the ChunkTemplate
 * struct. While ChunkTemplate is primarily a plain data container (defined in
 * ChunkTemplate.h), this .cpp file exists to support:
 *
 *  - Utility functions for debugging and validation
 *  - Pretty-print helpers for logging
 *  - Future expansion as the procedural generation pipeline evolves
 *
 * Context:
 * -----------------
 * Introduces the concept of reusable "chunk templates" that define
 * small, modular pieces of level geometry. These templates are loaded from JSON
 * files (via ChunkTemplateLoader) and later consumed by the chunk registry and
 * stitching system.
 *
 * The ChunkTemplate struct itself is intentionally lightweight and contains:
 *  - Tile layout (2D grid of tile IDs)
 *  - Entrance/exit connectivity flags
 *  - Difficulty and biome metadata
 *
 * This .cpp file provides optional helper methods that make it easier to debug
 * and inspect chunk templates during development.
 *
 * NOTE:
 * -----
 * If no helper functions are needed yet, this file remains minimal. It exists
 * to maintain a consistent structure with other engine components (e.g.,
 * Tilemap.cpp, Enemy.cpp, Player.cpp) and to support future expansion.
 */

#include "ChunkTemplate.h"
#include <iostream>     // for std::cout (debug printing)
#include <iomanip>      // for std::setw formatting


/**
 * PrintDebug()
 * ------------
 * Outputs a human-readable representation of the chunk template to stdout.
 *
 * This is extremely useful during SCRUM‑29 development when verifying:
 *  - JSON loading correctness
 *  - Tile grid dimensions
 *  - Entrance flags
 *  - Metadata values
 *
 * Example usage:
 *  ChunkTemplate chunk = ChunkTemplateLoader::LoadFromFile("chunk_01.json");
 *  chunk.PrintDebug();
 *
 * Output example:
 *  ChunkTemplate: chunk_01 (10x6)
 *  Entrances: L=0 R=1 T=0 B=1
 *  Difficulty: 2, Biome: default
 *  Tiles:
 *    1 1 1 1 1 1 1 1 1 1
 *    1 0 0 0 0 0 0 0 0 1
 *    ...
 */
void ChunkTemplate::PrintDebug() const
{
    std::cout << "ChunkTemplate: " << id
              << " (" << width << "x" << height << ")\n";

    std::cout << "Entrances: "
              << " L=" << entranceLeft
              << " R=" << entranceRight
              << " T=" << entranceTop
              << " B=" << entranceBottom << "\n";

    std::cout << "Difficulty: " << difficulty
              << ", Biome: " << biome << "\n";

    std::cout << "Tiles:\n";
    for (const auto& row : tiles)
    {
        std::cout << "  ";
        for (int t : row)
        {
            std::cout << t << " ";
        }
        std::cout << "\n";
    }

    std::cout << std::endl;
}
