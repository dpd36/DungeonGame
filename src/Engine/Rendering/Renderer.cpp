#include "Renderer.h"
#include "Engine/Rendering/TileRenderer.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"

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
        mWindowWidth(0),
        mWindowHeight(0)
    {
    }

    Renderer::~Renderer()
    {
        // ------------------------------------------------------------------------
        // TileRenderer destruction
        // ------------------------------------------------------------------------
        delete mTileRenderer;
        mTileRenderer = nullptr;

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

        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");   // crisp pixels for retro look
        SDL_SetWindowMinimumSize(mWindow, 800, 600);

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

        Game::DebugOverlay::Get().LogInfo("renderer", "Renderer initialization complete");
        return true;
    }

    void Renderer::Clear()
    {
        // Default clear to black; higher‑level systems can extend this later
        SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, 255);
        SDL_RenderClear(mRenderer);
        
        SDL_RenderSetScale(mRenderer, 1.0f, 1.0f);
        SDL_Rect full = {0, 0, mWindowWidth, mWindowHeight};
        SDL_RenderSetViewport(mRenderer, &full);
    }

    void Renderer::ApplyLogicalViewport()
    {
        if (!mRenderer || !mWindow) return;

        int windowW, windowH;
        SDL_GetWindowSize(mWindow, &windowW, &windowH);

        float scale = std::min(
            static_cast<float>(windowW) / 800.0f,
            static_cast<float>(windowH) / 600.0f
        );

        int viewportW = static_cast<int>(800 * scale);
        int viewportH = static_cast<int>(600 * scale);

        int viewportX = (windowW - viewportW) / 2;
        int viewportY = (windowH - viewportH) / 2;

        SDL_Rect viewportRect = { viewportX, viewportY, viewportW, viewportH };

        // FORCE scale and viewport every frame
        SDL_RenderSetScale(mRenderer, scale, scale);
        SDL_RenderSetViewport(mRenderer, &viewportRect);
        SDL_RenderSetClipRect(mRenderer, &viewportRect);   // important to prevent overflow

        SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, 255);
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
} // namespace Engine
