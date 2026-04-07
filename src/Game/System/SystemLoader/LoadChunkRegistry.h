#pragma once

#include <string>

namespace Game
{
    class TextureManager;

    /**
     * @brief Loads the ChunkRegistry.json file, resolves all paths,
     *        populates ChunkRegistry, and then loads all chunk templates.
     *
     * @param registryRoot Absolute path to the Data/Registries directory.
     * @param textureManager Reference to the engine texture manager.
     * @return true on success, false on any failure.
     */
    bool LoadChunkRegistry(const std::string& registryRoot,
                           TextureManager& textureManager);
}
