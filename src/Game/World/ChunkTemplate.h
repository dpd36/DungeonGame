/**
 * ChunkTemplate.h
 * ----------------
 * Defines the ChunkTemplate struct, which represents a reusable building block
 * for procedural dungeon generation. Each chunk template describes a small,
 * self‑contained room or corridor layout that the level generator can stitch
 * together to form a complete dungeon.
 *
 * Context:
 * -----------------
 * Introduces a modular, chunk‑based generation pipeline and
 * focuses specifically on defining the *data format* for these chunks.
 *
 * A ChunkTemplate is a lightweight, data‑only structure that stores:
 *  - Tile layout (2D grid of tile IDs)
 *  - Entrance/exit connectivity
 *  - Difficulty metadata
 *  - Biome/theme information
 *
 * These templates are loaded from JSON files (see ChunkTemplateLoader) and
 * later consumed by the chunk registry and stitching system (SCRUM‑35, SCRUM‑30).
 *
 * Responsibilities of ChunkTemplate:
 * ----------------------------------
 * - Represent a single chunk of level geometry.
 * - Store tile IDs in a 2D grid (vector<vector<int>>).
 * - Indicate which edges of the chunk connect to other chunks.
 * - Provide metadata used by the generator (difficulty, biome).
 *
 * What ChunkTemplate is NOT responsible for:
 * ------------------------------------------
 * - Loading JSON files (handled by ChunkTemplateLoader).
 * - Rendering tiles (handled by Tilemap / rendering system).
 * - Collision logic (handled by Tile / Tilemap in SCRUM‑64).
 * - Procedural stitching (handled by SCRUM‑35).
 *
 * This struct is intentionally simple and acts as only a data container.
 */

#pragma once
#include <string>
#include <vector>

struct ChunkTemplate
{
    /**
     * Unique identifier for this chunk template.
     * Example: "chunk_corridor_h", "chunk_boss_room"
     *
     * Used by:
     *  - Debugging
     *  - Registry indexing
     *  - Editor preview panels
     */
    std::string id;

    /**
     * Width and height of the chunk in tiles.
     *
     * These must match the dimensions of the `tiles` 2D array.
     * The loader validates this during SCRUM‑29.
     */
    int width = 0;
    int height = 0;

    /**
     * 2D grid of tile IDs.
     *
     * tiles[y][x] gives the tile ID at position (x, y).
     * Tile IDs correspond to entries in the TileSet (SCRUM‑39).
     *
     * Common IDs:
     *  - 0 = empty / floor
     *  - 1 = wall
     *  - 2 = treasure placeholder
     *  - 3 = hazard placeholder
     *
     * The generator does not interpret tile IDs directly — it simply passes
     * them to the Tilemap system, which handles collision and rendering.
     */
    std::vector<std::vector<int>> tiles;

    /**
     * Entrance flags indicating which edges of the chunk connect to other chunks.
     *
     * Example:
     *  entranceLeft = true  → generator may attach another chunk on the left.
     *
     * These flags are essential for:
     *  - Path continuity
     *  - Preventing dead‑ends (unless desired)
     *  - Ensuring valid dungeon topology
     */
    bool entranceLeft   = false;
    bool entranceRight  = false;
    bool entranceTop    = false;
    bool entranceBottom = false;

    /**
     * Difficulty rating for this chunk.
     *
     * Used by the generator to scale challenge as the player progresses.
     * Example:
     *  - 1 = trivial
     *  - 2 = easy
     *  - 3 = moderate
     *  - 4 = hard
     *  - 5 = boss arena
     */
    int difficulty = 1;

    /**
     * Biome or theme identifier.
     *
     * Examples:
     *  - "default"
     *  - "lava"
     *  - "crypt"
     *  - "forest"
     *
     * Allows the generator to filter chunks by biome when constructing themed
     * regions of the dungeon.
     */
    std::string biome;


// --- Derived metrics (computed after loading) ---
// These help difficulty scaling WITHOUT modifying JSON files

int emptyTileCount = 0;     // Number of open tiles (0)
int hazardTileCount = 0;    // Number of hazard tiles (3)
int solidTileCount = 0;     // Number of walls (1)

float hazardRatio = 0.0f;   // % of hazard tiles
float openRatio = 0.0f;     // % of empty tiles



    /**
     * PrintDebug()
     * ------------
     * Outputs a human-readable representation of the chunk template.
     * Useful during SCRUM‑29 testing to verify JSON loading correctness.
     */
    void PrintDebug() const;

};
