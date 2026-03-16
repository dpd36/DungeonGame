#pragma once

#include <string>
#include <unordered_map>
#include <SDL.h>

/**
 * TextureManager (ENGINE/RENDERING)
 * ------------------------------------------------------------
 * PURPOSE:
 *   Centralized loader, cache, and lifetime manager for all SDL_Texture
 *   assets used by the engine. Ensures textures are loaded once, stored
 *   efficiently, and destroyed cleanly during shutdown.
 *
 * ARCHITECTURAL ROLE:
 *   • Renderer owns a single TextureManager instance.
 *   • All textures used by the engine must be loaded through this class.
 *   • Prevents duplicate loads and ensures consistent texture ownership.
 *   • Uses SDL2_image for PNG decoding.
 *
 * RESPONSIBILITIES:
 *   • Load PNG textures from disk.
 *   • Convert SDL_Surface → SDL_Texture.
 *   • Cache textures by ID for reuse.
 *   • Provide lookup access for render systems.
 *   • Destroy all textures on Shutdown().
 *
 * NON‑RESPONSIBILITIES:
 *   • Rendering (handled by Renderer).
 *   • Tileset logic (handled by Tileset + TileRenderer).
 *   • Asset path resolution (caller provides full path).
 */
class TextureManager
{
public:
    TextureManager() = default;
    ~TextureManager() = default;

    bool Init(SDL_Renderer* renderer);
    void Shutdown();

    SDL_Texture* LoadTexture(const std::string& id, const std::string& path);
    SDL_Texture* GetTexture(const std::string& id) const;
    bool HasTexture(const std::string& id) const;
    void UnloadTexture(const std::string& id);

    /**
     * QueryTextureSize
     * ----------------
     * Retrieves the pixel dimensions of a previously loaded texture.
     *
     * PURPOSE:
     *   Allows game logic (e.g., Player, Enemy, UI, animation systems)
     *   to derive collision boxes, scaling factors, and layout from the
     *   *actual* texture size rather than hard‑coded constants.
     *
     * PARAMETERS:
     *   id  - Texture identifier used during LoadTexture()
     *   outW, outH - Output parameters receiving the width/height in pixels
     *
     * RETURNS:
     *   true  - Texture exists and dimensions were written to outW/outH
     *   false - Texture not found (outW/outH remain unchanged)
     *
     * NOTES:
     *   • This function does NOT load textures; they must already be loaded.
     *   • SDL_QueryTexture is used internally to retrieve dimensions.
     */
    bool QueryTextureSize(const std::string& id, int& outW, int& outH) const;

private:
    SDL_Renderer* m_Renderer = nullptr;
    std::unordered_map<std::string, SDL_Texture*> m_Textures;
};



