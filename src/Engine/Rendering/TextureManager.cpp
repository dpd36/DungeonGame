#include "Engine/Rendering/TextureManager.h"
#include <SDL_image.h>
#include "Engine/DebugSystem/DebugOverlay.h"

/**
 * TextureManager Implementation
 * ------------------------------------------------------------
 * PURPOSE:
 *   Centralized loader and lifetime manager for all SDL_Texture assets.
 *   This class ensures textures are:
 *     • Loaded once and cached
 *     • Owned and destroyed cleanly
 *     • Created using SDL2_image (PNG support)
 *
 * ARCHITECTURAL ROLE:
 *   • Renderer owns a single TextureManager instance.
 *   • All textures used by the engine must be loaded through this class.
 *   • Prevents duplicate loads and ensures clean shutdown.
 *
 * LOGGING:
 *   • All logs routed through DebugOverlay::Get().LogInfo/LogError.
 *   • No direct std::cout or std::cerr calls.
 */

// ============================================================================
// Init
// ----------------------------------------------------------------------------
// PURPOSE:
//   Initialize the TextureManager with the SDL_Renderer that will own all
//   created textures. Also initializes SDL2_image for PNG decoding.
//
// RETURNS:
//   true  → initialization succeeded
//   false → renderer invalid or SDL2_image failed to initialize
// ============================================================================
bool TextureManager::Init(SDL_Renderer* renderer)
{
    m_Renderer = renderer;

    if (!m_Renderer)
    {
        DebugOverlay::Get().LogError("[TextureManager] Init failed: renderer is null");
        return false;
    }

    // Initialize SDL2_image for PNG support
    int flags = IMG_INIT_PNG;
    if ((IMG_Init(flags) & flags) != flags)
    {
        DebugOverlay::Get().LogError(
            std::string("[TextureManager] IMG_Init failed: ") + IMG_GetError()
        );
        return false;
    }

    DebugOverlay::Get().LogInfo("[TextureManager] Initialized");
    return true;
}

// ============================================================================
// Shutdown
// ----------------------------------------------------------------------------
// PURPOSE:
//   Destroy all loaded textures and shut down SDL2_image.
//
// NOTES:
//   • Renderer::~Renderer() calls this automatically.
//   • After shutdown, the manager is in a clean, reusable state.
// ============================================================================
void TextureManager::Shutdown()
{
    // Destroy all cached textures
    for (auto& pair : m_Textures)
    {
        if (pair.second)
        {
            SDL_DestroyTexture(pair.second);
        }
    }

    m_Textures.clear();
    m_Renderer = nullptr;

    // Shut down SDL2_image
    IMG_Quit();

    DebugOverlay::Get().LogInfo("[TextureManager] Shutdown complete");
}

// ============================================================================
// LoadTexture
// ----------------------------------------------------------------------------
// PURPOSE:
//   Load a PNG texture from disk, convert it to an SDL_Texture, and store it
//   in the internal cache. If the texture is already loaded, return the cached
//   version instead.
//
// PARAMETERS:
//   id   → unique identifier for the texture (e.g., "player", "tileset")
//   path → file path to the PNG asset
//
// RETURNS:
//   SDL_Texture* → valid texture pointer or nullptr on failure
// ============================================================================
SDL_Texture* TextureManager::LoadTexture(const std::string& id, const std::string& path)
{
    // Temporary test to see what is calling Loadtexture
    // tttttttttttttttttttttttttttttttttttttttttttttttttt
    {
    DebugOverlay::Get().LogInfo(
        std::string("[TextureManager] LoadTexture called: id='") +
        id + "', path='" + path + "'"
    );
    }


    // Check if already loaded
    auto it = m_Textures.find(id);
    if (it != m_Textures.end())
    {
        return it->second;
    }

    // Load PNG into an SDL_Surface
    SDL_Surface* surface = IMG_Load(path.c_str());
    if (!surface)
    {
        DebugOverlay::Get().LogError(
            std::string("[TextureManager] Failed to load PNG '") +
            path + "': " + IMG_GetError()
        );
        return nullptr;
    }

    // Convert surface to GPU texture
    SDL_Texture* texture = SDL_CreateTextureFromSurface(m_Renderer, surface);
    SDL_FreeSurface(surface);

    if (!texture)
    {
        DebugOverlay::Get().LogError(
            std::string("[TextureManager] Failed to create texture from '") +
            path + "': " + SDL_GetError()
        );
        return nullptr;
    }

    // Store in cache
    m_Textures[id] = texture;

    DebugOverlay::Get().LogInfo(
        std::string("[TextureManager] Loaded texture: ") + id +
        " (" + path + ")"
    );

    return texture;
}

// ============================================================================
// GetTexture
// ----------------------------------------------------------------------------
// PURPOSE:
//   Retrieve a previously loaded texture by ID.
//
// RETURNS:
//   SDL_Texture* → valid pointer or nullptr if not found
// ============================================================================
SDL_Texture* TextureManager::GetTexture(const std::string& id) const
{
    auto it = m_Textures.find(id);
    if (it != m_Textures.end())
    {
        return it->second;
    }
    return nullptr;
}

// ============================================================================
// UnloadTexture
// ----------------------------------------------------------------------------
// PURPOSE:
//   Remove a single texture from memory and from the cache.
//
// NOTES:
//   • Safe to call even if the texture does not exist.
// ============================================================================
void TextureManager::UnloadTexture(const std::string& id)
{
    auto it = m_Textures.find(id);
    if (it == m_Textures.end())
        return;

    if (it->second)
    {
        SDL_DestroyTexture(it->second);
    }

    m_Textures.erase(it);

    DebugOverlay::Get().LogInfo(
        std::string("[TextureManager] Unloaded texture: ") + id
    );
}

// ============================================================================
// HasTexture
// ----------------------------------------------------------------------------
// PURPOSE:
//   Check whether a texture with the given ID is already loaded in the cache.
//   This allows systems to validate asset availability without retrieving
//   or creating textures.
//
// NOTES:
//   • Does NOT load or modify textures.
//   • Purely a lookup helper for validation, debugging, and asset management.
//   • Useful for preventing duplicate loads or verifying required assets.
// ============================================================================
bool TextureManager::HasTexture(const std::string& id) const
{
    return m_Textures.find(id) != m_Textures.end();
}


// ============================================================================
// QueryTextureSize
// ----------------------------------------------------------------------------
// PURPOSE:
//   Retrieve the pixel width and height of a previously loaded texture.
//   This allows gameplay systems (Player, Enemy, UI, animation) to derive
//   collision boxes and scaling from the actual PNG dimensions.
//
// NOTES:
//   • Does NOT load textures — the texture must already exist in the cache.
//   • outW and outH are only modified on success.
//   • Returns false if the ID is missing or SDL_QueryTexture fails.
// ============================================================================
bool TextureManager::QueryTextureSize(const std::string& id, int& outW, int& outH) const
{
    auto it = m_Textures.find(id);
    if (it == m_Textures.end())
        return false;

    SDL_Texture* tex = it->second;
    if (!tex)
        return false;

    if (SDL_QueryTexture(tex, nullptr, nullptr, &outW, &outH) != 0)
        return false;

    return true;
}

