#include "Engine/Rendering/TextureManager.h"
#include <iostream>

// ============================================================================
// LoadTexture
// ----------------------------------------------------------------------------
// PURPOSE:
//   Load an image file from disk and convert it into an SDL_Texture.
// ============================================================================
SDL_Texture* TextureManager::LoadTexture(SDL_Renderer* renderer,
                                         const std::string& path)
{
    if (!renderer)
    {
        std::cerr << "[TextureManager] ERROR: renderer is null.\n";
        return nullptr;
    }

    // Load image into an SDL_Surface
    SDL_Surface* surface = IMG_Load(path.c_str());
    if (!surface)
    {
        std::cerr << "[TextureManager] IMG_Load failed for '" << path
                  << "': " << IMG_GetError() << "\n";
        return nullptr;
    }

    // Convert surface to texture
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);

    if (!texture)
    {
        std::cerr << "[TextureManager] SDL_CreateTextureFromSurface failed for '"
                  << path << "': " << SDL_GetError() << "\n";
        return nullptr;
    }

    return texture;
}