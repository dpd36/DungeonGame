#include "Engine/Rendering/Renderer.h"
#include "Engine/Rendering/TileRenderer.h"

#include "Game/Player/Player.h"
#include "Game/Systems/Enemy/Enemy.h"
#include "Game/Systems/Item/Item.h"

#include <iostream>



// ============================================================================
// Renderer (ENGINE/RENDERING)
// ----------------------------------------------------------------------------
// PURPOSE:
//   Centralized rendering system for the entire engine. Renderer owns the
//   SDL_Window, SDL_Renderer, TextureManager, and all rendering subsystems
//   (including TileRenderer). Game code interacts ONLY with Renderer and never
//   touches SDL directly.
//
// RESPONSIBILITIES:
//   • Initialize SDL video subsystem.
//   • Create and manage the SDL window + renderer.
//   • Own TextureManager (loads and stores textures).
//   • Own TileRenderer (low-level tile drawing subsystem).
//   • Load and store textures for all game entities (player, enemies, items).
//   • Provide high-level rendering entry points (Clear, Present, RenderX).
//   • Keep SDL completely hidden from Game.cpp.
//
// ARCHITECTURAL NOTES:
//   • Renderer belongs to ENGINE/RENDERING.
//   • Game code must NEVER call SDL_RenderCopy, SDL_RenderPresent, etc.
//   • Renderer is the ONLY class allowed to access SDL_Renderer.
//   • TileRenderer handles tilemap drawing; Renderer handles entities.
//   • DebugOverlay is allowed temporary access via GetSDLRenderer().
//
// FUTURE EXTENSIONS (NOT IN SCRUM‑43):
//   • Camera system (world → screen transforms).
//   • Render batching.
//   • Lighting/shader pipeline.
//   • UI rendering subsystem.
//   • Multiple render passes (world, UI, debug).
//
// ============================================================================

Renderer::Renderer()
    : mWindow(nullptr),
      mRenderer(nullptr),
      mTileset(nullptr),
      mTileRenderer(nullptr),
      mPlayerTexture(nullptr),
      mEnemyTexture(nullptr),
      mItemTexture(nullptr)
{
    // Constructor intentionally empty — initialization happens in Init().
}

Renderer::~Renderer()
{
    // ------------------------------------------------------------------------
    // Destroy entity textures
    // ------------------------------------------------------------------------
    if (mPlayerTexture) { SDL_DestroyTexture(mPlayerTexture); mPlayerTexture = nullptr; }
    if (mEnemyTexture)  { SDL_DestroyTexture(mEnemyTexture);  mEnemyTexture  = nullptr; }
    if (mItemTexture)   { SDL_DestroyTexture(mItemTexture);   mItemTexture   = nullptr; }

    // ------------------------------------------------------------------------
    // Destroy tileset texture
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
//   load all textures (tileset, player, enemy, item).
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
    // Load tileset texture
    // ------------------------------------------------------------------------
    mTileset = mTextureManager.LoadTexture(mRenderer, "assets/tileset.png");
    if (!mTileset)
    {
        std::cerr << "[Renderer] Failed to load tileset texture.\n";
        return false;
    }

    // ------------------------------------------------------------------------
    // Load entity textures
    // ------------------------------------------------------------------------
    mPlayerTexture = mTextureManager.LoadTexture(mRenderer, "assets/player.png");
    mEnemyTexture  = mTextureManager.LoadTexture(mRenderer, "assets/enemy.png");
    mItemTexture   = mTextureManager.LoadTexture(mRenderer, "assets/item.png");

    if (!mPlayerTexture || !mEnemyTexture || !mItemTexture)
    {
        std::cerr << "[Renderer] Failed to load one or more entity textures.\n";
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
// ============================================================================
void Renderer::Present()
{
    SDL_RenderPresent(mRenderer);
}

// ============================================================================
// RenderTilemap
// ----------------------------------------------------------------------------
// PURPOSE:
//   High-level entry point for tilemap rendering.
//
// ============================================================================
void Renderer::RenderTilemap(const Tilemap& map)
{
    if (!mTileRenderer || !mTileset)
        return;

    mTileRenderer->RenderTilemap(mTileset, map);
}

// ============================================================================
// RenderPlayer
// ----------------------------------------------------------------------------
// PURPOSE:
//   Draw the player using the player texture.
//
// ============================================================================
void Renderer::RenderPlayer(const Player& player)
{
    SDL_Rect rect;
    rect.w = static_cast<int>(player.GetWidth());
    rect.h = static_cast<int>(player.GetHeight());
    rect.x = static_cast<int>(player.GetX() - rect.w * 0.5f);
    rect.y = static_cast<int>(player.GetY() - rect.h);

    SDL_RenderCopy(mRenderer, mPlayerTexture, nullptr, &rect);
}

// ============================================================================
// RenderEnemies
// ----------------------------------------------------------------------------
// PURPOSE:
//   Draw all enemies using the enemy texture.
//
// ============================================================================
void Renderer::RenderEnemies(const std::vector<Enemy>& enemies)
{
    for (const auto& enemy : enemies)
    {
        SDL_Rect rect;
        rect.w = static_cast<int>(enemy.GetWidth());
        rect.h = static_cast<int>(enemy.GetHeight());
        rect.x = static_cast<int>(enemy.GetX() - rect.w * 0.5f);
        rect.y = static_cast<int>(enemy.GetY() - rect.h);

        SDL_RenderCopy(mRenderer, mEnemyTexture, nullptr, &rect);
    }
}

// ============================================================================
// RenderItems
// ----------------------------------------------------------------------------
// PURPOSE:
//   Draw all dropped items using the item texture.
//
// ============================================================================
void Renderer::RenderItems(const std::vector<std::unique_ptr<Item>>& items)
{
    for (const auto& item : items)
    {
        SDL_Rect rect;
        rect.w = static_cast<int>(item->GetWidth());
        rect.h = static_cast<int>(item->GetHeight());
        rect.x = static_cast<int>(item->GetX() - rect.w * 0.5f);
        rect.y = static_cast<int>(item->GetY() - rect.h);

        SDL_RenderCopy(mRenderer, mItemTexture, nullptr, &rect);
    }
}

// ============================================================================
// GetSDLRenderer
// ----------------------------------------------------------------------------
// PURPOSE:
//   Temporary escape hatch for DebugOverlay, which still uses SDL directly.
//   This will be removed once DebugOverlay is migrated into the engine.
//
// ============================================================================
SDL_Renderer* Renderer::GetSDLRenderer() const
{
    return mRenderer;
}