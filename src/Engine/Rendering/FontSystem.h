#pragma once

#include <string>
#include <unordered_map>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

// ============================================================================
//  FontSystem
// ----------------------------------------------------------------------------
//  Centralized loader, cache, and renderer for TTF fonts.
//
//  OVERVIEW
//  --------
//  FontSystem wraps SDL_ttf and provides:
//    • Init / Shutdown lifecycle matching TextureManager
//    • LoadFont(id, path, ptSize) — loads and caches a TTF_Font
//    • DrawText(...)             — renders a string directly to the SDL renderer
//
//  ARCHITECTURAL ROLE
//  ------------------
//  • Owned exclusively by Engine::Renderer (alongside TextureManager).
//  • UI systems (MenuUIButton, UIScreens) receive a pointer via
//    RendererSystem::GetFontSystem().
//  • FontSystem does NOT own SDL_Renderer; it borrows the pointer set
//    during Init().
//
//  LIFECYCLE
//  ---------
//  Renderer::Init()     → FontSystem::Init(sdlRenderer)
//  Renderer::~Renderer() → FontSystem::Shutdown()
//
//  FONT IDs
//  --------
//  Fonts are keyed by a plain string ID (e.g. "default", "groovy").
//  Use LoadFont() to register a font before drawing with it.
// ============================================================================

namespace Engine
{
    class FontSystem
    {
    public:
        FontSystem() = default;
        ~FontSystem() = default;

        // Initialize SDL_ttf and store the renderer.
        // Returns false if SDL_ttf fails to initialize.
        bool Init(SDL_Renderer* renderer);

        // Destroy all loaded fonts and shut down SDL_ttf.
        void Shutdown();

        // Load a TTF font from disk and cache it under the given id.
        // If id is already loaded, the existing font is returned without reloading.
        // Returns false on failure.
        bool LoadFont(const std::string& id,
                      const std::string& path,
                      int ptSize);

        // Returns true if the font id has been loaded.
        bool HasFont(const std::string& id) const;

        // Draw a UTF-8 string at (x, y) in the given color using the named font.
        // No-op if fontId is not loaded or renderer is null.
        void DrawText(const std::string& fontId,
                      const std::string& text,
                      int x, int y,
                      SDL_Color color) const;

        // Draw text centered horizontally within a rectangle.
        void DrawTextCentered(const std::string& fontId,
                              const std::string& text,
                              const SDL_Rect&    bounds,
                              SDL_Color          color) const;

        // Returns the pixel width and height of text rendered with the given font.
        // Returns {0, 0} if the font is not loaded.
        SDL_Point MeasureText(const std::string& fontId,
                              const std::string& text) const;

        // Renders text to a new SDL_Texture and returns it.
        SDL_Texture* RenderTextToTexture(const std::string& fontId,
                                 const std::string& text,
                                 SDL_Color color);

    private:
        SDL_Renderer*                              m_renderer = nullptr;
        std::unordered_map<std::string, TTF_Font*> m_fonts;
    };
} // namespace Engine
