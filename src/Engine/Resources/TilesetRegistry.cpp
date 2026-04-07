/**
 * ============================================================================
 * @file TilesetRegistry.cpp
 * @brief Implementation of runtime tileset registry + cache.
 *
 * This registry loads tileset PNG + layout JSON on demand when chunks load.
 * It replaces the old TilesetFileRegistry system.
 *
 * ============================================================================
 */

#include "Engine/Resources/TilesetRegistry.h"
#include "Game/System/SystemLoader/LoadTileset.h"
#include "Engine/Core/Logging/Log.h"

#include <stdexcept>

namespace Game
{

std::unordered_map<int, TilesetRegistry::Entry> TilesetRegistry::registry;

// ----------------------------------------------------------------------------
// Has
// ----------------------------------------------------------------------------
bool TilesetRegistry::Has(int tilesetId)
{
    return registry.count(tilesetId) > 0;
}

// ----------------------------------------------------------------------------
// Load
// ----------------------------------------------------------------------------
bool TilesetRegistry::Load(int tilesetId,
                           const std::string& pngPath,
                           const std::string& metadataPath,
                           TextureManager& tm)
{
    if (Has(tilesetId))
    {
        Log::Info("TilesetRegistry",
                  "Tileset %d already loaded, skipping.",
                  tilesetId);
        return true;
    }

    Log::Info("TilesetRegistry",
              "Loading tileset %d\n  PNG: %s\n  Layout JSON: %s",
              tilesetId,
              pngPath.c_str(),
              metadataPath.c_str());

    Entry e;

    // 1. Load texture
    e.texture = tm.LoadTexture(std::to_string(tilesetId), pngPath);
    if (!e.texture)
    {
        Log::Error("TilesetRegistry",
                   "Failed to load tileset PNG: %s",
                   pngPath.c_str());
        return false;
    }

    // 2. Load layout JSON (SystemLoader module)
    if (!Game::TilesetLoader::LoadTilesetMetadata(metadataPath, e.metadata))
    {
        Log::Error("TilesetRegistry",
                   "Failed to load tileset layout JSON: %s",
                   metadataPath.c_str());
        return false;
    }

    // 3. Store in registry
    registry[tilesetId] = std::move(e);

    Log::Info("TilesetRegistry",
              "Tileset %d loaded successfully.",
              tilesetId);

    return true;
}

// ----------------------------------------------------------------------------
// GetTexture
// ----------------------------------------------------------------------------
SDL_Texture* TilesetRegistry::GetTexture(int tilesetId)
{
    auto it = registry.find(tilesetId);
    if (it == registry.end())
    {
        Log::Error("TilesetRegistry",
                   "GetTexture: Unknown tileset ID %d",
                   tilesetId);
        throw std::runtime_error("TilesetRegistry: Unknown tileset ID");
    }
    return it->second.texture;
}

// ----------------------------------------------------------------------------
// GetMetadata
// ----------------------------------------------------------------------------
const Tileset& TilesetRegistry::GetMetadata(int tilesetId)
{
    auto it = registry.find(tilesetId);
    if (it == registry.end())
    {
        Log::Error("TilesetRegistry",
                   "GetMetadata: Unknown tileset ID %d",
                   tilesetId);
        throw std::runtime_error("TilesetRegistry: Unknown tileset ID");
    }
    return it->second.metadata;
}

} // namespace Game
