#pragma once

#include <string>

/**
 * @brief Describes how to interpret a tileset texture (PNG) as a grid of tiles.
 *
 * A Tileset defines the slicing rules for a tile sheet image. It contains only
 * metadata and file paths — no SDL types, no rendering logic, and no texture
 * ownership. Rendering systems (TileRenderer, TextureManager) consume this data
 * but do not modify it.
 *
 * Responsibilities:
 *  - Store tile dimensions (width/height in pixels)
 *  - Store grid layout (columns/rows)
 *  - Store the path to the PNG texture
 *
 * Non‑Responsibilities:
 *  - Loading textures (handled by TextureManager)
 *  - Rendering tiles (handled by TileRenderer)
 *  - Loading tilemaps (handled by TilemapLoader)
 */
struct Tileset
{
    /** Path to the PNG file containing the tile sheet. */
    std::string texturePath;

    /** Width of a single tile in pixels. */
    int tileWidth = 0;

    /** Height of a single tile in pixels. */
    int tileHeight = 0;

    /** Number of tile columns in the PNG. */
    int columns = 0;

    /** Number of tile rows in the PNG. */
    int rows = 0;

    /**
     * @brief Returns true if the tileset contains valid slicing metadata.
     *
     * A tileset is considered valid if:
     *  - tileWidth  > 0
     *  - tileHeight > 0
     *  - columns    > 0
     *  - rows       > 0
     *  - texturePath is not empty
     */
    bool IsValid() const noexcept;
};
