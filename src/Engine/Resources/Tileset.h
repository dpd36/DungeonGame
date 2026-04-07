#pragma once

#include <vector>
#include <cstddef>
#include "Engine/Resources/TileMetadata.h"

/**
 * ============================================================================
 * @file Tileset.h
 * @brief Metadata describing how to interpret a tileset PNG as a grid of tiles.
 *
 * OVERVIEW
 * --------
 * Tileset is a pure metadata container. It defines how a PNG tilesheet is
 * sliced into individual tiles and provides per‑tile TileMetadata.
 *
 * Tileset does NOT:
 *   • Load PNG files (TextureManager handles that)
 *   • Load JSON (SystemLoader handles that)
 *   • Perform rendering or collision
 *
 * NEW ARCHITECTURE
 * ----------------
 * - Tileset JSON contains ONLY layout (tileWidth, tileHeight, columns, rows).
 * - Per‑tile metadata is resolved from TileMetadataRegistry.
 * - Tileset no longer stores texturePath.
 *
 * ============================================================================
 */

namespace Game
{
    struct Tileset
    {
        int tileWidth  = 0;   ///< Width of a single tile in pixels
        int tileHeight = 0;   ///< Height of a single tile in pixels

        int columns = 0;      ///< Number of tile columns in the PNG
        int rows    = 0;      ///< Number of tile rows in the PNG

        /**
         * @brief Per‑tile metadata array.
         * Size MUST be columns * rows after loading.
         */
        std::vector<TileMetadata> tiles;

        // ---------------------------------------------------------------------
        // Validation + metadata access
        // ---------------------------------------------------------------------
        bool IsValid() const noexcept;

        std::size_t GetTileCount() const noexcept;

        /**
         * @brief Returns metadata for a given tile ID.
         *        If out of range, returns a default TileMetadata{}.
         */
        const TileMetadata& GetMetadata(std::size_t id) const noexcept;

        int GetTileWidth()  const noexcept { return tileWidth; }
        int GetTileHeight() const noexcept { return tileHeight; }
    };
} // namespace Game
