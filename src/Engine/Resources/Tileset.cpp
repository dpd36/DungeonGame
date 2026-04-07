#include "Engine/Resources/Tileset.h"

/**
 * ============================================================================
 * @file Tileset.cpp
 * @brief Implementation of Tileset metadata helpers.
 *
 * Tileset performs lightweight structural validation and provides safe access
 * to per‑tile metadata. It does NOT load textures or perform rendering.
 *
 * ============================================================================
 */

namespace Game
{
    bool Tileset::IsValid() const noexcept
    {
        return tileWidth  > 0 &&
               tileHeight > 0 &&
               columns    > 0 &&
               rows       > 0 &&
               tiles.size() == GetTileCount();
    }

    std::size_t Tileset::GetTileCount() const noexcept
    {
        if (columns <= 0 || rows <= 0)
            return 0;

        return static_cast<std::size_t>(columns) *
               static_cast<std::size_t>(rows);
    }

    const TileMetadata& Tileset::GetMetadata(std::size_t id) const noexcept
    {
        static TileMetadata defaultMeta{}; // safe fallback

        const std::size_t count = GetTileCount();

        if (id < count && tiles.size() == count)
            return tiles[id];

        return defaultMeta;
    }
} // namespace Game
