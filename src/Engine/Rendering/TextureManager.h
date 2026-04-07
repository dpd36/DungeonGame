#pragma once

#include <string>
#include <unordered_map>
#include <SDL.h>

/**
 * ============================================================================
 * @file TextureManager.h
 * @brief Centralized loader, cache, and lifetime manager for SDL_Texture assets.
 *
 * OVERVIEW
 * --------
 * TextureManager is the engine’s unified GPU texture manager. It ensures:
 *   • Textures are loaded once and cached by ID
 *   • All textures are destroyed cleanly on shutdown
 *   • SDL2_image is initialized for PNG decoding
 *   • Renderer and ECS systems share a single texture source of truth
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * • Owned exclusively by Renderer (ENGINE/RENDERING layer)
 * • ECS systems (RendererSystem, SpriteDataLoader) retrieve textures via:
 *       TextureManager::GetTexture(id)
 * • Prevents duplicate loads and ensures deterministic texture ownership
 *
 * RESPONSIBILITIES
 * ----------------
 * • Load PNG textures from disk (via SDL2_image)
 * • Convert SDL_Surface → SDL_Texture
 * • Cache textures by string ID
 * • Provide lookup and validation helpers
 * • Destroy all textures during Shutdown()
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Rendering (Renderer + RendererSystem handle that)
 * • Tileset logic (Tileset + TileRenderer)
 * • Asset path resolution (caller provides full path)
 * • Animation or ECS logic
 *
 * DEBUG INTEGRATION
 * -----------------
 * • All logs routed through DebugOverlay (LogInfo / LogError)
 * • No std::cout or std::cerr
 *
 * LIFECYCLE
 * ---------
 * Renderer::Init() calls:
 *     TextureManager::Init(renderer)
 *
 * Renderer::~Renderer() calls:
 *     TextureManager::Shutdown()
 *
 * ============================================================================
 */
namespace Game
{
    class TextureManager
    {
    public:
        TextureManager() = default;
        ~TextureManager() = default;

        /**
         * @brief Initialize the manager with the SDL_Renderer that will own all textures.
         *
         * Initializes SDL2_image (PNG support) and stores the renderer pointer.
         *
         * @return true on success, false on failure.
         */
        bool Init(SDL_Renderer* renderer);

        /**
         * @brief Destroy all textures and shut down SDL2_image.
         *
         * After Shutdown(), the manager is in a clean, reusable state.
         */
        void Shutdown();

        /**
         * @brief Load a PNG texture from disk and cache it under the given ID.
         *
         * If the texture is already loaded, the cached version is returned.
         *
         * @param id   Unique identifier for the texture (e.g., "player", "tileset").
         * @param path Filesystem path to the PNG asset.
         * @return SDL_Texture* or nullptr on failure.
         */
        SDL_Texture* LoadTexture(const std::string& id, const std::string& path);

        /**
         * @brief Retrieve a previously loaded texture by ID.
         *
         * @return SDL_Texture* or nullptr if not found.
         */
        SDL_Texture* GetTexture(const std::string& id) const;

        /**
         * @brief Check whether a texture with the given ID is already loaded.
         *
         * Pure lookup — does not load or modify textures.
         */
        bool HasTexture(const std::string& id) const;

        /**
         * @brief Remove a single texture from memory and from the cache.
         *
         * Safe to call even if the texture does not exist.
         */
        void UnloadTexture(const std::string& id);

        /**
         * @brief Retrieve the pixel dimensions of a previously loaded texture.
         *
         * @param id   Texture identifier used during LoadTexture().
         * @param outW Output width in pixels (written only on success).
         * @param outH Output height in pixels (written only on success).
         *
         * @return true if the texture exists and dimensions were retrieved.
         */
        bool QueryTextureSize(const std::string& id, int& outW, int& outH) const;

    private:
        SDL_Renderer* m_Renderer = nullptr;  // Borrowed, not owned
        std::unordered_map<std::string, SDL_Texture*> m_Textures;
    };
} // namespace Game