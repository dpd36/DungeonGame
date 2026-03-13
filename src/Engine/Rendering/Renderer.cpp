#include "Engine/Rendering/Renderer.h"
#include <iostream>


// ============================================================================
// Renderer (ENGINE/RENDERING)
// ----------------------------------------------------------------------------
// PURPOSE:
//   The high-level rendering system for the engine. Renderer owns the
//   SDL_Window, SDL_Renderer, TextureManager, and all rendering subsystems
//   (including TileRenderer). Game code interacts ONLY with Renderer and never
//   touches SDL directly.
//
// RESPONSIBILITIES:
//   • Initialize SDL video subsystem.
//   • Create and manage the SDL window + renderer.
//   • Own TextureManager (loads and stores textures).
//   • Own TileRenderer (low-level tile drawing subsystem).
//   • Provide high-level rendering entry points (Clear, Present, RenderTilemap).
//   • Keep SDL completely hidden from Game.cpp.
//
// ARCHITECTURAL NOTES:
//   • Renderer belongs to ENGINE/RENDERING.
//   • Game code must NEVER call SDL_RenderCopy, SDL_RenderPresent, etc.
//   • Renderer delegates tile drawing to TileRenderer.
//   • Renderer owns textures; TileRenderer only uses them.
//   • Renderer is the ONLY class allowed to access SDL_Renderer.
//
// FUTURE EXTENSIONS (NOT IN SCRUM‑43):
//   • Camera system (world → screen transforms).
//   • Render batching.
//   • Lighting/shader pipeline.
//   • UI rendering subsystem.
//   • Multiple render passes (world, UI, debug).
//
// ============================================================================


/*
Renderer::Renderer()
    : mWindow(nullptr),
      mRenderer(nullptr),
      mTileset(nullptr),
      mTileRenderer(nullptr)
{
    // Constructor intentionally empty — initialization happens in Init().
}

Renderer::~Renderer()
{
    // ------------------------------------------------------------------------
    // Destroy tileset texture (if loaded)
    // ------------------------------------------------------------------------
    if (mTileset)
    {
        SDL_DestroyTexture(mTileset);
        mTileset = nullptr;
    }

    // ------------------------------------------------------------------------
    // Destroy TileRenderer subsystem
    // ------------------------------------------------------------------------
    delete mTileRenderer;
    mTileRenderer = nullptr;

    // ------------------------------------------------------------------------
    // Destroy SDL renderer + window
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
    // Shutdown SDL
    // ------------------------------------------------------------------------
    SDL_Quit();
}

// ============================================================================
// Init
// ----------------------------------------------------------------------------
// PURPOSE:
//   Initialize SDL, create the window + renderer, construct TileRenderer, and
//   load the tileset texture via TextureManager.
//
// PARAMETERS:
//   title  - Window title string
//   width  - Window width in pixels
//   height - Window height in pixels
//
// RETURNS:
//   true  - Initialization succeeded
//   false - Initialization failed (error printed to stderr)
//
// ARCHITECTURAL NOTES:
//   • Renderer owns the SDL_Renderer and passes it to TileRenderer.
//   • TextureManager loads textures but does NOT own the SDL_Renderer.
//   • Tileset is loaded once and reused every frame.
//
// ============================================================================
bool Renderer::Init(const char* title, int width, int height)
{
    // ------------------------------------------------------------------------
    // Initialize SDL video subsystem
    // ------------------------------------------------------------------------
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        std::cerr << "[Renderer] SDL_Init failed: " << SDL_GetError() << "\n";
        return false;
    }

    // ------------------------------------------------------------------------
    // Create SDL window
    // ------------------------------------------------------------------------
    mWindow = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_SHOWN
    );

    if (!mWindow)
    {
        std::cerr << "[Renderer] SDL_CreateWindow failed: "
                  << SDL_GetError() << "\n";
        return false;
    }

    // ------------------------------------------------------------------------
    // Create SDL renderer (hardware accelerated + vsync)
    // ------------------------------------------------------------------------
    mRenderer = SDL_CreateRenderer(
        mWindow,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!mRenderer)
    {
        std::cerr << "[Renderer] SDL_CreateRenderer failed: "
                  << SDL_GetError() << "\n";
        return false;
    }

    // ------------------------------------------------------------------------
    // Create TileRenderer subsystem (borrows mRenderer)
    // ------------------------------------------------------------------------
    mTileRenderer = new TileRenderer(mRenderer);

    // ------------------------------------------------------------------------
    // Load tileset texture (TextureManager owns the loading logic)
    // ------------------------------------------------------------------------
    mTileset = mTextureManager.LoadTexture(mRenderer, "assets/tileset.png");

    if (!mTileset)
    {
        std::cerr << "[Renderer] Failed to load tileset texture.\n";
        return false;
    }

    return true;
}

// ============================================================================
// Clear
// ----------------------------------------------------------------------------
// PURPOSE:
//   Clear the screen to a solid color (currently black).
//
// ARCHITECTURAL NOTES:
//   • Game code must NOT call SDL_RenderClear directly.
//   • Renderer controls the frame lifecycle.
//
// ============================================================================
void Renderer::Clear()
{
    SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, 255);
    SDL_RenderClear(mRenderer);
}

// ============================================================================
// Present
// ----------------------------------------------------------------------------
// PURPOSE:
//   Present the backbuffer to the screen.
//
// ARCHITECTURAL NOTES:
//   • Game code must NOT call SDL_RenderPresent directly.
//   • Renderer controls the frame lifecycle.
//
// ============================================================================
void Renderer::Present()
{
    SDL_RenderPresent(mRenderer);
}

// ============================================================================
// RenderTilemap
// ----------------------------------------------------------------------------
// PURPOSE:
//   High-level entry point for tilemap rendering. Game.cpp calls this function,
//   and Renderer delegates the actual tile drawing to TileRenderer.
//
// ARCHITECTURAL NOTES:
//   • Game code never touches SDL_RenderCopy.
//   • Renderer ensures tileset + TileRenderer are valid before drawing.
//   • TileRenderer handles world-space math + tile selection.
//
// ============================================================================
void Renderer::RenderTilemap(const Tilemap& map)
{
    if (!mTileRenderer || !mTileset)
        return;

    mTileRenderer->RenderTilemap(mTileset, map);
}

*/