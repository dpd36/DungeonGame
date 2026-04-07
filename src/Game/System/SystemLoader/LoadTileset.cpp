#include "Game/System/SystemLoader/LoadTileset.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Engine/Core/Logging/Log.h"
#include "Game/World/TileMetadataRegistry.h"

#include <nlohmann/json.hpp>

namespace Game
{

bool TilesetLoader::LoadTilesetMetadata(const std::string& path, Tileset& out)
{
    nlohmann::json data = LoadJsonFile(path);
    if (data.is_null())
    {
        Log::Error("LoadTileset",
                   "Failed to load tileset JSON: %s",
                   path.c_str());
        return false;
    }

    // -------------------------------------------------------------------------
    // Layout fields only
    // -------------------------------------------------------------------------
    out.tileWidth  = data.value("tileWidth", 0);
    out.tileHeight = data.value("tileHeight", 0);
    out.columns    = data.value("columns", 0);
    out.rows       = data.value("rows", 0);

    if (out.tileWidth <= 0 || out.tileHeight <= 0 ||
        out.columns <= 0 || out.rows <= 0)
    {
        Log::Error("LoadTileset",
                   "Invalid tileset layout in %s "
                   "(tileWidth=%d, tileHeight=%d, columns=%d, rows=%d)",
                   path.c_str(),
                   out.tileWidth, out.tileHeight,
                   out.columns, out.rows);
        return false;
    }

    const int tileCount = out.columns * out.rows;

    // -------------------------------------------------------------------------
    // Validate against global TileMetadataRegistry
    // -------------------------------------------------------------------------
    const int globalCount = TileMetadataRegistry::GetCount();
    if (tileCount > globalCount)
    {
        Log::Error("LoadTileset",
                   "Tileset in %s requires %d tiles, but global "
                   "TileMetadataRegistry only defines %d.",
                   path.c_str(),
                   tileCount, globalCount);
        return false;
    }

    // -------------------------------------------------------------------------
    // Resolve per‑tile metadata from global registry
    // -------------------------------------------------------------------------
    out.tiles.clear();
    out.tiles.reserve(tileCount);

    for (int index = 0; index < tileCount; ++index)
    {
        if (!TileMetadataRegistry::HasIndex(index))
        {
            Log::Error("LoadTileset",
                       "Tileset in %s references tile index %d, "
                       "but global TileMetadataRegistry does not define it.",
                       path.c_str(),
                       index);
            return false;
        }

        out.tiles.push_back(TileMetadataRegistry::GetByIndex(index));
    }

    Log::Info("LoadTileset",
              "Loaded tileset layout from %s "
              "(tileWidth=%d, tileHeight=%d, columns=%d, rows=%d, tiles=%d).",
              path.c_str(),
              out.tileWidth, out.tileHeight,
              out.columns, out.rows,
              tileCount);

    return true;
}

} // namespace Game
