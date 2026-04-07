#pragma once

/**
 * ============================================================================
 * @file TilesetRegistry.h
 * @brief Runtime registry + cache for tileset textures and layout metadata.
 *
 * OVERVIEW
 * --------
 * TilesetRegistry loads tilesets ON DEMAND when chunks are loaded.
 *
 * Each chunk provides:
 *   • tilesetPath      (PNG)
 *   • tilesetMetadata  (JSON, layout-only)
 *
 * TilesetRegistry:
 *   • Loads PNG via TextureManager
 *   • Loads layout JSON via LoadTilesetMetadata (SystemLoader module)
 *   • Resolves per‑tile metadata from TileMetadataRegistry (inside loader)
 *   • Stores both in a runtime cache keyed by tilesetId
 *   • Prevents duplicate loads
 *
 * INVARIANTS
 * ----------
 * - No file I/O occurs outside this registry.
 * - All paths passed to Load() MUST be absolute.
 * - tilesetId is numeric and comes from ChunkTemplate::tilesetId.
 *
 * ============================================================================
 */

#include <string>
#include <unordered_map>

#include "Engine/Rendering/TextureManager.h"
#include "Engine/Resources/Tileset.h"

namespace Game
{

class TilesetRegistry
{
public:
    static bool Has(int tilesetId);

    static bool Load(int tilesetId,
                     const std::string& pngPath,
                     const std::string& metadataPath,
                     TextureManager& tm);

    static SDL_Texture* GetTexture(int tilesetId);

    static const Tileset& GetMetadata(int tilesetId);

private:
    struct Entry
    {
        SDL_Texture* texture = nullptr;
        Tileset      metadata;
    };

    static std::unordered_map<int, Entry> registry;
};

} // namespace Game
