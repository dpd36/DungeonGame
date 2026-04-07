#pragma once

#include <string>
#include "Engine/Rendering/TextureManager.h"

namespace Game
{
    /**
     * @brief Load all chunk templates listed in ChunkRegistry.
     *
     * PRECONDITIONS
     * -------------
     * • LoadChunkRegistry has already:
     *      - Loaded ChunkRegistry.json
     *      - Parsed all entries
     *      - Resolved ALL paths to absolute
     *      - Populated ChunkRegistry::registryEntries
     *
     * • All paths in ChunkRegistryEntry are absolute.
     *
     * • TilesetRegistry::Load requires a TextureManager reference.
     */
    bool LoadChunkTemplates(TextureManager& tm);
}