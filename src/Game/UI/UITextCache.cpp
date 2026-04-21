#include "Game/UI/UITextCache.h"
#include "ECS/Systems/RendererSystem.h"
#include "Engine/Rendering/FontSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"

UITextCache& UITextCache::Get()
{
    static UITextCache instance;
    return instance;
}

void UITextCache::Init(Game::RendererSystem* rendererSystem)
{
    m_rendererSystem = rendererSystem;
    m_fontSystem     = rendererSystem ? rendererSystem->GetFontSystem() : nullptr;

    if (!m_fontSystem)
    {
        Game::DebugOverlay::Get().LogError("UITextCache",
            "Init failed: FontSystem not available.");
    }
}

void UITextCache::Shutdown()
{
    for (auto& [key, tex] : m_cache)
    {
        if (tex)
            SDL_DestroyTexture(tex);
    }
    m_cache.clear();

    Game::DebugOverlay::Get().LogInfo("UITextCache", "Cache cleared.");
}

SDL_Texture* UITextCache::GetTexture(const std::string& key,
                                     const std::string& fontId,
                                     const std::string& text,
                                     SDL_Color color)
{
    // Already cached?
    auto it = m_cache.find(key);
    if (it != m_cache.end())
        return it->second;

    if (!m_fontSystem)
    {
        Game::DebugOverlay::Get().LogError("UITextCache",
            "GetTexture failed: FontSystem not initialized.");
        return nullptr;
    }

    // Render new texture
    SDL_Texture* tex =
        m_fontSystem->RenderTextToTexture(fontId, text, color);

    if (!tex)
    {
        Game::DebugOverlay::Get().LogError("UITextCache",
            "Failed to render text for key: " + key);
        return nullptr;
    }

    m_cache[key] = tex;
    return tex;
}
