#pragma once

#include <string>
#include <unordered_map>
#include <SDL.h>

namespace Game
{
    class RendererSystem;
}

namespace Engine
{
    class FontSystem;
}

// ============================================================================
//  UITextCache
// ----------------------------------------------------------------------------
//  Centralized cache for pre-rendered UI text.
//
//  Responsibilities:
//    • Render text ONCE using FontSystem → SDL_Texture*
//    • Cache textures by a user-defined key
//    • Return cached textures instantly on subsequent requests
//    • Destroy all textures on Shutdown()
//
//  Notes:
//    • Caller does NOT destroy returned textures — cache owns them.
//    • Keys should be unique per visual variant (e.g. "start_normal").
//    • Ideal for menus, HUD, dialogue, tooltips, etc.
// ============================================================================
class UITextCache
{
public:
    // Singleton access
    static UITextCache& Get();

    // Must be called once after RendererSystem + FontSystem are initialized.
    void Init(Game::RendererSystem* rendererSystem);

    // Destroy all cached textures.
    void Shutdown();

    // Retrieve a cached texture or render it if missing.
    //
    // key:     Unique identifier for this text variant.
    // fontId:  FontSystem font ID (must be loaded).
    // text:    The UTF-8 string to render.
    // color:   SDL_Color for the text.
    //
    // Returns: SDL_Texture* owned by the cache.
    SDL_Texture* GetTexture(const std::string& key,
                            const std::string& fontId,
                            const std::string& text,
                            SDL_Color color);

private:
    UITextCache() = default;
    ~UITextCache() = default;

    // Non-copyable
    UITextCache(const UITextCache&) = delete;
    UITextCache& operator=(const UITextCache&) = delete;

private:
    Game::RendererSystem* m_rendererSystem = nullptr;
    Engine::FontSystem*   m_fontSystem     = nullptr;

    std::unordered_map<std::string, SDL_Texture*> m_cache;
};
