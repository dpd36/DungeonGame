#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <string>

// ============================================================================
// TextureManager
// ----------------------------------------------------------------------------
// PURPOSE:
//   Lightweight helper for loading textures from disk. Renderer owns all
//   textures; TextureManager simply loads them.
//
// ARCHITECTURAL ROLE:
//   • Belongs to ENGINE/RENDERING.
//   • Does NOT own SDL_Renderer.
//   • Does NOT store textures internally.
//   • Provides a clean API for loading textures.
//   • Keeps SDL_image usage isolated from game code.
//
// ============================================================================
class TextureManager
{
public:
    TextureManager() = default;
    ~TextureManager() = default;

    // ------------------------------------------------------------------------
    // LoadTexture
    // ------------------------------------------------------------------------
    // PURPOSE:
    //   Load an image file from disk and convert it into an SDL_Texture.
    //
    // PARAMETERS:
    //   renderer - SDL_Renderer used to create the texture
    //   path     - filesystem path to the image file
    //
    // RETURNS:
    //   SDL_Texture* on success
    //   nullptr on failure
    //
    // NOTES:
    //   • Renderer owns the returned texture and must destroy it.
    //   • Supports PNG, JPG, BMP, etc. (via SDL_image).
    // ------------------------------------------------------------------------
    SDL_Texture* LoadTexture(SDL_Renderer* renderer, const std::string& path);
};