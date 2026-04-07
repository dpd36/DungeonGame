#include "Engine/Rendering/TextureManager.h"
#include <SDL_image.h>
#include "Engine/DebugSystem/DebugOverlay.h"
#include <filesystem>

/**
 * ============================================================================
 * @file TextureManager.cpp
 * @brief Centralized loader, cache, and lifetime manager for SDL_Texture assets.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * TextureManager is the ONLY subsystem in the engine permitted to load PNG
 * files from disk. All other systems (including SpriteDataLoader and
 * SystemLoader) must route texture loading through this class.
 *
 * SystemLoader:
 *   • Resolves all project-relative paths to absolute paths
 *   • Passes absolute PNG paths to SpriteDataLoader
 *
 * SpriteDataLoader:
 *   • Calls TextureManager::LoadTexture(id, absolutePath)
 *   • Never performs file I/O
 *   • Never resolves paths
 *
 * TextureManager:
 *   • Loads PNG files via SDL2_image
 *   • Converts surfaces to GPU textures
 *   • Caches textures by logical ID (e.g., "player_run")
 *   • Owns and destroys all textures on shutdown
 *
 * RESPONSIBILITIES
 * ----------------
 * • Load PNG files from absolute paths
 * • Cache textures to prevent duplicate loads
 * • Destroy textures cleanly on shutdown
 * • Provide texture lookup by ID
 * • Provide texture size queries
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * • Does NOT load JSON
 * • Does NOT parse sprite metadata
 * • Does NOT resolve paths (SystemLoader does this)
 * • Does NOT manage SpriteSheets or animations
 *
 * INVARIANTS
 * ----------
 * • All paths passed to LoadTexture() MUST be absolute.
 * • TextureManager performs file I/O ONLY for PNG loading.
 * • All textures are owned exclusively by TextureManager.
 *
 * LIFETIME
 * --------
 * • Renderer owns a single TextureManager instance.
 * • Textures remain valid until Shutdown() is called.
 *
 * ============================================================================
 */

namespace Game
{
    bool TextureManager::Init(SDL_Renderer* renderer)
    {
        m_Renderer = renderer;

        if (!m_Renderer)
        {
            DebugOverlay::Get().LogError("texture", "Init failed: renderer is null");
            return false;
        }

        // Initialize SDL2_image for PNG support
        int flags = IMG_INIT_PNG;
        if ((IMG_Init(flags) & flags) != flags)
        {
            DebugOverlay::Get().LogError(
                "texture",
                std::string("IMG_Init failed: ") + IMG_GetError()
            );
            return false;
        }

        DebugOverlay::Get().LogInfo("texture", "TextureManager initialized");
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

        DebugOverlay::Get().LogInfo("texture", "TextureManager shutdown complete");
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
        DebugOverlay::Get().LogInfo(
            "texture",
            "LoadTexture called: id='" + id +
            "', path='" + path + "'"
        );

        // ------------------------------------------------------------------------
        // Enforce unique texture IDs
        // ------------------------------------------------------------------------
        auto it = m_Textures.find(id);
        if (it != m_Textures.end())
        {
            DebugOverlay::Get().LogError(
                "texture",
                "ERROR: Duplicate texture ID detected: '" + id +
                "'. Texture IDs must be unique. This indicates a bug in the loader."
            );
            return it->second; // return existing texture to avoid crash
        }

        // ------------------------------------------------------------------------
        // Load PNG into SDL_Surface
        // ------------------------------------------------------------------------
        if (!std::filesystem::exists(path))
        {
            DebugOverlay::Get().LogError(
                "texture",
                "File does not exist: " + path
            );
            return nullptr;
        }

        SDL_Surface* surface = IMG_Load(path.c_str());
        if (!surface)
        {
            DebugOverlay::Get().LogError(
                "texture",
                "FAILED to load PNG '" + path +
                "' — IMG_Error: " + IMG_GetError()
            );
            return nullptr;
        }

        SDL_Texture* texture = SDL_CreateTextureFromSurface(m_Renderer, surface);
        SDL_FreeSurface(surface);

        if (!texture)
        {
            DebugOverlay::Get().LogError(
                "texture",
                "FAILED to create texture from '" + path +
                "' — SDL_Error: " + SDL_GetError()
            );
            return nullptr;
        }

        m_Textures[id] = texture;

        DebugOverlay::Get().LogInfo(
            "texture",
            "Loaded texture: " + id +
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
            "texture",
            "Unloaded texture: " + id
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
} // namespace Game