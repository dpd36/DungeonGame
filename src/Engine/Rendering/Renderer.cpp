#include "Renderer.h"
#include "Engine/Rendering/TileRenderer.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/Rendering/Render3DBackend.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Rendering/BackdropRenderer.h"

#include <SDL2/SDL.h>

/**
 * ============================================================================
 * @file Renderer.cpp
 * @brief Core SDL rendering backend for the engine.
 *
 * OVERVIEW
 * --------
 * Renderer is the low‑level rendering backend responsible for:
 *   • Initializing and shutting down SDL video subsystems
 *   • Creating and owning the SDL_Window and SDL_Renderer
 *   • Managing the TextureManager (GPU texture lifetime)
 *   • Owning TileRenderer for tilemap drawing
 *
 * ARCHITECTURAL NOTES
 * -------------------
 * • Renderer does NOT:
 *      - Load tilesets from JSON
 *      - Perform file existence checks
 *      - Decide which tileset to use
 *      - Know about chunks, biomes, or gameplay data
 *
 * • Tileset selection and path resolution are owned by higher‑level systems:
 *      ChunkTemplate → Tilemap → Game/World loader.
 *   Those systems call into TextureManager / TileRenderer explicitly.
 *
 * • Renderer is intentionally minimal and isolated from gameplay logic.
 *
 * LIFECYCLE
 * ---------
 * Renderer::Init():
 *   - Initializes SDL
 *   - Creates window + renderer
 *   - Initializes TextureManager
 *   - Creates TileRenderer
 *
 * Renderer::~Renderer():
 *   - Destroys TileRenderer
 *   - Shuts down TextureManager
 *   - Destroys SDL_Renderer and SDL_Window
 *   - Calls SDL_Quit()
 *
 * ERROR HANDLING
 * --------------
 * • All failures are logged via DebugOverlay with clear subsystem tags.
 * • Init() returns false on any failure; caller decides how to proceed.
 *
 * ============================================================================
 */

namespace Engine
{
    Renderer::Renderer()
        : mWindow(nullptr),
        mRenderer(nullptr),
        mTileRenderer(nullptr),
        mBackdropRenderer(nullptr),
        mWindowWidth(0),
        mWindowHeight(0)
    {
    }

    Renderer::~Renderer()
    {
        // ------------------------------------------------------------------------
        // BackdropRenderer destruction
        // ------------------------------------------------------------------------
        delete mBackdropRenderer;
        mBackdropRenderer = nullptr;

        // ------------------------------------------------------------------------
        // TileRenderer destruction
        // ------------------------------------------------------------------------
        delete mTileRenderer;
        mTileRenderer = nullptr;

        delete mRender3DBackend;
        mRender3DBackend = nullptr;

        // ------------------------------------------------------------------------
        // FontSystem shutdown
        // ------------------------------------------------------------------------
        mFontSystem.Shutdown();

        // ------------------------------------------------------------------------
        // TextureManager shutdown
        // ------------------------------------------------------------------------
        mTextureManager.Shutdown();

        // ------------------------------------------------------------------------
        // SDL renderer + window destruction
        // ------------------------------------------------------------------------
        if (mRenderer)
        {
            SDL_DestroyRenderer(mRenderer);
            mRenderer = nullptr;
        }

        if (mWindow)
        {
            SDL_DestroyWindow(mWindow);
            mWindow = nullptr;
        }

        // ------------------------------------------------------------------------
        // SDL shutdown
        // ------------------------------------------------------------------------
        SDL_Quit();
    }

    bool Renderer::Init(const char* title, int width, int height)
    {
        mWindowWidth  = width;
        mWindowHeight = height;

        // ------------------------------------------------------------------------
        // SDL Initialization
        // ------------------------------------------------------------------------
        if (SDL_Init(SDL_INIT_VIDEO) != 0)
        {
            Game::DebugOverlay::Get().LogError(
                "renderer",
                std::string("SDL_Init failed: ") + SDL_GetError()
            );
            return false;
        }

        // ------------------------------------------------------------------------
        // Window Creation
        // ------------------------------------------------------------------------
        mWindow = SDL_CreateWindow(
            title,
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            width,
            height,
            SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
        );

        if (!mWindow)
        {
            Game::DebugOverlay::Get().LogError(
                "renderer",
                std::string("SDL_CreateWindow failed: ") + SDL_GetError()
            );
            return false;
        }

        // ------------------------------------------------------------------------
        // Renderer Creation
        // ------------------------------------------------------------------------
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

        mRenderer = SDL_CreateRenderer(
            mWindow,
            -1,
            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        );

        if (!mRenderer)
        {
            Game::DebugOverlay::Get().LogError(
                "renderer",
                std::string("SDL_CreateRenderer failed: ") + SDL_GetError()
            );
            return false;
        }

        SDL_RenderSetLogicalSize(mRenderer, 800, 600);

        // ------------------------------------------------------------------------
        // TextureManager Initialization
        // ------------------------------------------------------------------------
        if (!mTextureManager.Init(mRenderer))
        {
            Game::DebugOverlay::Get().LogError("texture", "TextureManager Init failed");
            return false;
        }

        // ------------------------------------------------------------------------
        // TileRenderer Creation
        // ------------------------------------------------------------------------
        mTileRenderer = new Game::TileRenderer(mRenderer);
        if (!mTileRenderer)
        {
            Game::DebugOverlay::Get().LogError(
                "renderer",
                "Failed to create TileRenderer"
            );
            return false;
        }

        // ------------------------------------------------------------------------
        // BackdropRenderer Creation
        // ------------------------------------------------------------------------
        mBackdropRenderer = new Game::BackdropRenderer(mRenderer);
        if (!mBackdropRenderer)
        {
            Game::DebugOverlay::Get().LogError(
                "renderer",
                "Failed to create BackdropRenderer"
            );
            return false;
        }

        mBackdropRenderer->SetTextureManager(&mTextureManager);

        // ------------------------------------------------------------------------
        // FontSystem Initialization
        // ------------------------------------------------------------------------
        if (!mFontSystem.Init(mRenderer))
        {
            Game::DebugOverlay::Get().LogError("renderer", "FontSystem Init failed");
            return false;
        }

        mRender3DBackend = new Engine::Render3DBackend();
        if (!mRender3DBackend)
        {
            Game::DebugOverlay::Get().LogError(
                "renderer",
                "Failed to allocate Render3DBackend"
            );
            return false;
        }

        if (!mRender3DBackend->Initialize())
        {
            Game::DebugOverlay::Get().LogError(
                "renderer",
                "Render3DBackend initialization failed"
            );
            return false;
        }

        Game::DebugOverlay::Get().LogInfo("renderer", "Renderer initialization complete");
        return true;
    }

    void Renderer::Clear()
    {
        // Default clear to black; higher‑level systems can extend this later
        SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, 255);
        SDL_RenderClear(mRenderer);
    }

    void Renderer::Present()
    {
        SDL_RenderPresent(mRenderer);
    }

    SDL_Renderer* Renderer::GetSDLRenderer() const
    {
        return mRenderer;
    }

    Game::TextureManager& Renderer::GetTextureManager()
    {
        return mTextureManager;
    }

    Game::TileRenderer* Renderer::GetTileRenderer() const
    {
        return mTileRenderer;
    }

    Game::BackdropRenderer* Renderer::GetBackdropRenderer() const
    {
        return mBackdropRenderer;
    }

    Engine::FontSystem& Renderer::GetFontSystem()
    {
        return mFontSystem;
    }

    Engine::Render3DBackend* Renderer::GetRender3DBackend() const
    {
        return mRender3DBackend;
    }
} // namespace Engine
