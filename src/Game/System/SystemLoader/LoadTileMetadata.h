#pragma once

#include <string>

namespace Game
{
    /**
     * @brief Load TileMetadata.json → TileMetadataRegistry
     */
    bool LoadTileMetadata(const std::string& assetsRoot);
}
