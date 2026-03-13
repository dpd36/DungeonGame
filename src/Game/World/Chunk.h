/**
 * Chunk.h
 * -------
 * Defines the Chunk struct, the runtime representation of a single procedural
 * dungeon segment. A Chunk is instantiated from a ChunkTemplate and includes
 * additional runtime metadata (position in world, connections, validation state).
 *
 * Key Responsibilities:
 *  - Store the tile grid (from template)
 *  - Track world position and connection points for stitching
 *  - Hold validation results (playable path exists, no impossible jumps)
 *  - Provide query methods (tile at position, is solid, etc.)
 *
 * This struct is lightweight and immutable after creation (except for position).
 * It is used by the level generator during stitching and by the Tilemap system
 * for rendering/collision.
 */

#pragma once
#include "Game/World/ChunkTemplate.h"
#include <SDL2/SDL.h>
#include <vector>
#include <optional>
#include <string>


struct Chunk {
    // ── Core Data (from template) ──
    std::string id;                     // e.g. "chunk_corridor_h"
    int width = 0;                      // tiles wide
    int height = 0;                     // tiles tall
    std::vector<std::vector<int>> tiles; // tiles[y][x] = tile ID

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
    bool IsValidTilePos(int tx, int ty) const {
        return tx >= 0 && tx < width && ty >= 0 && ty < height;
    }

    int GetTile(int tx, int ty) const {
        if (!IsValidTilePos(tx, ty)) return -1; // invalid = empty
        return tiles[ty][tx];
    }

    bool IsSolid(int tx, int ty) const {
        int tile = GetTile(tx, ty);
        return tile > 0; // assume >0 = solid wall/platform
    }

    // Returns the global world rect in pixels (assuming TILE_SIZE = 32)
    SDL_Rect GetWorldRect(int tileSize = 32) const {
        return {
            worldX * tileSize,
            worldY * tileSize,
            width * tileSize,
            height * tileSize
        };
    }

    // Debug print (for console testing)
    void PrintDebug() const;
};