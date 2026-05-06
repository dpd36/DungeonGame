#pragma once

/**
 * @file Renderer.h
 * @brief Core SDL rendering backend for the engine.
 *
 * OVERVIEW
 * --------
 * Renderer is the engine’s low‑level rendering backend. It owns:
 *   • SDL_Window
 *   • SDL_Renderer
 *   • TextureManager
 *   • TileRenderer
 *
 * Renderer does NOT draw gameplay entities directly. All entity rendering
 * (players, enemies, items, projectiles, etc.) is handled by the ECS
 * RendererSystem using SpriteComponent + SpriteSheet + TextureManager.
 *
 * PUBLIC API
 * ----------
 * Renderer exposes only the minimal API required by the engine:
 *   • Init()                   → Initialize SDL, window, renderer, and subsystems
 *   • Clear()                  → Begin frame (clear backbuffer)
 *   • Present()                → End frame (present backbuffer)
 *   • GetSDLRenderer()         → Used by ECS RendererSystem for SDL_RenderCopy()
 *   • GetTextureManager()      → ECS / loaders use this to fetch/load textures
 *   • GetTileRenderer()        → Tilemap drawing (Tilemap / world rendering)
 *   • GetWindowWidth/Height()  → Window dimensions for camera / layout logic
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * Renderer belongs to ENGINE/RENDERING and is intentionally isolated from
 * gameplay logic. It:
 *   • Initializes SDL video subsystems
 *   • Creates the window and GPU renderer
 *   • Owns TextureManager (GPU texture lifetime)
 *   • Owns TileRenderer (tilemap drawing)
 *
 * Renderer does NOT:
 *   • Load tilesets from JSON or config files
 *   • Decide which tileset to use
 *   • Perform file existence checks for assets
 *   • Know about chunks, biomes, or gameplay classes
 *   • Perform animation logic or world updates
 *
 * Tileset selection and path resolution are owned by higher‑level systems:
 *   ChunkTemplate → Tilemap → Game/World loader.
 * Those systems call into TextureManager / TileRenderer explicitly.
 */

#include <SDL2/SDL.h>
#include "Engine/Rendering/TextureManager.h"
#include "Engine/Rendering/FontSystem.h"

namespace Engine
{
    class Renderer;
    class Camera;
    class Render3DBackend;

    // Forward declare Game types
}
namespace Game
{
    class Tilemap;
    class TileRenderer;
    class BackdropRenderer;
}
namespace Engine
{
    class Renderer
    {
    public:
        Renderer();
        ~Renderer();

        // Initialization
        bool Init(const char* title, int width, int height);

        // Frame lifecycle
        void Clear();
        void Present();

        // Escape hatch for ECS RendererSystem
        SDL_Renderer* GetSDLRenderer() const;

        // Accessor for TextureManager
        Game::TextureManager& GetTextureManager();

        // Accessor for TileRenderer
        Game::TileRenderer* GetTileRenderer() const;

        // Accessor for BackdropRenderer
        Game::BackdropRenderer* GetBackdropRenderer() const;

        // Accessor for FontSystem
        Engine::FontSystem& GetFontSystem();

        // Accessor for the hidden OpenGL backend used by upcoming 3D systems.
        Engine::Render3DBackend* GetRender3DBackend() const;

        // Window dimensions
        SDL_Window* GetWindow() const { return mWindow; }
        int GetWindowWidth() const { return mWindowWidth; }
        int GetWindowHeight() const { return mWindowHeight; }

        // Logical game resolution (always 800x600)
        int GetLogicalWidth() const { return 800; }
        int GetLogicalHeight() const { return 600; }

    private:
        int mWindowWidth  = 0;
        int mWindowHeight = 0;

        // SDL core objects
        SDL_Window*   mWindow   = nullptr;
        SDL_Renderer* mRenderer = nullptr;

        // Rendering subsystems
        Game::TextureManager       mTextureManager;
        Engine::FontSystem         mFontSystem;
        Game::TileRenderer*  mTileRenderer = nullptr;
        Game::BackdropRenderer* mBackdropRenderer = nullptr;
        Engine::Render3DBackend* mRender3DBackend = nullptr;
    };
} // namespace Engine
