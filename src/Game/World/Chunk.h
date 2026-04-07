/**
 * Chunk.h
 * -------
 * Defines the Chunk struct, the runtime representation of a single procedural
 * dungeon segment. A Chunk is instantiated from a ChunkTemplate and includes
 * additional runtime metadata (position in world, connections, validation state).
 *
 * Key Responsibilities:
 *  - Store the tile grid (copied from template)
 *  - Track world position and connection points for stitching
 *  - Hold validation results (playable path exists, no impossible jumps)
 *  - Provide query methods (tile at position, is solid, etc.)
 *
 * This struct is lightweight and immutable after creation (except for position).
 * It is used by the level generator during stitching and by the Tilemap system
 * for rendering/collision.
 *
 * Related Tasks:
 *  - SCRUM-28 (Chunk Data Structure): this is the primary output of that task
 *  - SCRUM-30 (Stitching Logic): uses worldX/Y and exit flags
 *  - SCRUM-35 (Validation Pass): populates isPlayable
 */

#pragma once
#include "Game/World/ChunkTemplate.h"
#include <SDL2/SDL.h>
#include <vector>
#include <optional>
#include <string>

namespace Game
{
    struct Chunk {
        // ── Core Data (copied from template) ──
        std::string id;                     // e.g. "chunk_corridor_h"
        int width = 0;                      // tiles wide
        int height = 0;                     // tiles tall
        std::vector<std::vector<int>> tiles; // tiles[y][x] = tile ID
        std::string tilesetPath;            // JSON / asset path for this chunk's tileset

        // ── Connectivity (for stitching) ──
        bool hasLeftExit   = false;
        bool hasRightExit  = false;
        bool hasTopExit    = false;
        bool hasBottomExit = false;

        // World-space position (set during stitching)
        int worldX = 0;  // left edge in world tiles
        int worldY = 0;  // top edge in world tiles

        // ── Validation / Metadata (set by generator or validator) ──
        bool isPlayable = false;             // has valid path from left→right
        std::optional<int> difficultyRating; // 1–5, copied from template
        std::string biome;                   // copied from template

        // ── Helper Methods ──

        /**
         * IsValidTilePos(int tx, int ty) const
         * ------------------------------------
         * Checks whether the given tile coordinates are within the chunk bounds.
         *
         * @param tx  Tile x-coordinate (column)
         * @param ty  Tile y-coordinate (row)
         * @return    true if coordinates are valid, false otherwise
         */
        bool IsValidTilePos(int tx, int ty) const {
            return tx >= 0 && tx < width && ty >= 0 && ty < height;
        }

        /**
         * GetTile(int tx, int ty) const
         * -----------------------------
         * Returns the tile ID at the specified position, or -1 if out of bounds.
         *
         * @param tx  Tile x-coordinate
         * @param ty  Tile y-coordinate
         * @return    Tile ID (0 = empty, >0 = solid, <0 = invalid)
         */
        int GetTile(int tx, int ty) const {
            if (!IsValidTilePos(tx, ty)) return -1;
            return tiles[ty][tx];
        }

        /**
         * IsSolid(int tx, int ty) const
         * -----------------------------
         * Checks if the tile at the given position is considered solid (wall/platform).
         * Uses the convention that tile ID > 0 = solid.
         *
         * @param tx  Tile x-coordinate
         * @param ty  Tile y-coordinate
         * @return    true if solid, false if empty or invalid
         */
        bool IsSolid(int tx, int ty) const {
            int tile = GetTile(tx, ty);
            return tile > 0;
        }

        /**
         * GetWorldRect(int tileSize = 32) const
         * -------------------------------------
         * Returns the bounding rectangle of the chunk in world pixel space.
         *
         * Assumes a fixed tile size (default 32 pixels) and uses worldX/Y as origin.
         * Used for rendering, collision, and camera culling.
         *
         * @param tileSize  Size of each tile in pixels (default 32)
         * @return          SDL_Rect in pixel coordinates
         */
        SDL_Rect GetWorldRect(int tileSize = 32) const {
            return {
                worldX * tileSize,
                worldY * tileSize,
                width * tileSize,
                height * tileSize
            };
        }

        /**
         * PrintDebug() const
         * ------------------
         * Outputs a human-readable representation of the chunk to stdout.
         * Useful for debugging generation, stitching, and validation results.
         *
         * Prints:
         *  - ID, dimensions, world position
         *  - Exit flags
         *  - Playability and metadata
         *  - First 5 rows of tile grid
         */
        void PrintDebug() const;
    };
} // namespace Game