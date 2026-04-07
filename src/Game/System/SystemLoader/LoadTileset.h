#pragma once

/**
 * ============================================================================
 * @file LoadTileset.h
 * @brief Loader module for tileset layout JSON.
 *
 * OVERVIEW
 * --------
 * LoadTilesetMetadata:
 *   • Loads a tileset JSON file (absolute path)
 *   • Parses ONLY:
 *        - tileWidth
 *        - tileHeight
 *        - columns
 *        - rows
 *   • Resolves per‑tile TileMetadata from TileMetadataRegistry
 *
 * This module performs NO texture loading.
 *
 * ============================================================================
 */

#include <string>
#include "Engine/Resources/Tileset.h"

namespace Game
{
    class TilesetLoader
    {
    public:
        static bool LoadTilesetMetadata(const std::string& path,
                                        Tileset& out);
    };
}
