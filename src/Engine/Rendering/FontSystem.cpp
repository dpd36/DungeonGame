#include "Engine/Rendering/FontSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"

namespace Engine
{
    bool FontSystem::Init(SDL_Renderer* renderer)
    {
        m_renderer = renderer;

        if (TTF_Init() != 0)
        {
            Game::DebugOverlay::Get().LogError("FontSystem",
                std::string("TTF_Init failed: ") + TTF_GetError());
            return false;
        }

        Game::DebugOverlay::Get().LogInfo("FontSystem", "SDL_ttf initialized");
        return true;
    }

    void FontSystem::Shutdown()
    {
        for (auto& [id, font] : m_fonts)
        {
            if (font)
                TTF_CloseFont(font);
        }
        m_fonts.clear();

        TTF_Quit();
        Game::DebugOverlay::Get().LogInfo("FontSystem", "FontSystem shut down");
    }

    bool FontSystem::LoadFont(const std::string& id,
                              const std::string& path,
                              int ptSize)
    {
        if (m_fonts.count(id))
            return true; // already loaded

        TTF_Font* font = TTF_OpenFont(path.c_str(), ptSize);
        if (!font)
        {
            Game::DebugOverlay::Get().LogError("FontSystem",
                "Failed to load font '" + id + "' from " + path +
                ": " + TTF_GetError());
            return false;
        }

        m_fonts[id] = font;
        Game::DebugOverlay::Get().LogInfo("FontSystem",
            "Loaded font '" + id + "' (pt=" + std::to_string(ptSize) + ")");
        return true;
    }

    bool FontSystem::HasFont(const std::string& id) const
    {
        return m_fonts.count(id) > 0;
    }

    void FontSystem::DrawText(const std::string& fontId,
                              const std::string& text,
                              int x, int y,
                              SDL_Color color) const
    {
        if (!m_renderer || text.empty())
            return;

        auto it = m_fonts.find(fontId);
        if (it == m_fonts.end())
            return;

        SDL_Surface* surface = TTF_RenderUTF8_Solid(it->second, text.c_str(), color);
        if (!surface)
            return;

        SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, surface);
        SDL_FreeSurface(surface);

        if (!texture)
            return;

        int w = 0, h = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &w, &h);

        SDL_Rect dst{x, y, w, h};
        SDL_RenderCopy(m_renderer, texture, nullptr, &dst);
        SDL_DestroyTexture(texture);
    }

    void FontSystem::DrawTextCentered(const std::string& fontId,
                                      const std::string& text,
                                      const SDL_Rect&    bounds,
                                      SDL_Color          color) const
    {
        SDL_Point size = MeasureText(fontId, text);
        if (size.x == 0 && size.y == 0)
            return;

        int x = bounds.x + (bounds.w - size.x) / 2;
        int y = bounds.y + (bounds.h - size.y) / 2;
        DrawText(fontId, text, x, y, color);
    }

    SDL_Point FontSystem::MeasureText(const std::string& fontId,
                                      const std::string& text) const
    {
        auto it = m_fonts.find(fontId);
        if (it == m_fonts.end())
            return {0, 0};

        int w = 0, h = 0;
        TTF_SizeUTF8(it->second, text.c_str(), &w, &h);
        return {w, h};
    }

    SDL_Texture* FontSystem::RenderTextToTexture(const std::string& fontId,
                                                const std::string& text,
                                                SDL_Color color)
    {
        if (!m_renderer || text.empty())
            return nullptr;

        auto it = m_fonts.find(fontId);
        if (it == m_fonts.end())
            return nullptr;

        // Render text to surface
        SDL_Surface* surface = TTF_RenderUTF8_Solid(it->second, text.c_str(), color);
        if (!surface)
            return nullptr;

        // Convert to texture
        SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, surface);
        SDL_FreeSurface(surface);

        return texture; // caller owns it and must SDL_DestroyTexture()
    }


} // namespace Engine
