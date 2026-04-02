/**
 * @file Renderer.cpp
 * @brief Centralized rendering system for the entire engine.
 *
 * Renderer owns the SDL_Window, SDL_Renderer, TextureManager, and all
 * rendering subsystems. Game code interacts ONLY with Renderer and never
 * touches SDL directly.
 *
 * @note 2026-03-10 (SCRUM‑130)
 *       - Introduced RendererConfig + JSON loader.
 *       - Added tileset loading via TextureManager.
 *       - Integrated TileRenderer for map rendering.
 *
 * @note 2026-03-13 (SCRUM‑132)
 *       - Added entity texture loading (player, enemy, items).
 *       - Updated initialization order and error handling.
 *
 * @note 2026-03-16 (Runtime Validation Cleanup)
 *       - Removed all std::cout debug output.
 *       - Standardized notation and formatting across all render functions.
 *       - Fixed RenderEnemies() to align sprites with physics AABB
 *         (matching RenderPlayer() behavior).
 *       - Prepared Renderer for upcoming SpriteData-driven animation system.
 */

#include "Engine/Rendering/Renderer.h"
#include "Engine/Rendering/TileRenderer.h"
#include "Engine/Rendering/TextureManager.h"

#include "Game/Player/Player.h"
#include "Game/Systems/Enemy/Enemy.h"
#include "Game/Systems/Item/Item.h"

#include "Engine/DebugSystem/DebugOverlay.h"

// NEW: Config system
#include "RendererConfig.h"
#include "RendererConfigLoader.h"
#include <filesystem>
#include <iostream>

// ============================================================================
// Renderer (ENGINE/RENDERING)
// ----------------------------------------------------------------------------
// PURPOSE:
//   Centralized rendering system for the entire engine. Renderer owns the
//   SDL_Window, SDL_Renderer, TextureManager, and all rendering subsystems.
//   Game code interacts ONLY with Renderer and never touches SDL directly.
// ============================================================================

Renderer::Renderer()
    : mWindow(nullptr),
      mRenderer(nullptr),
      mTileset(nullptr),
      mTileRenderer(nullptr),
      mPlayerTexture(nullptr),
      mEnemyTexture(nullptr),
      mItemTexture(nullptr),
      mTitleFont(nullptr),
      mMenuFont(nullptr),
      mMainMenuTitle(nullptr)
{
}

Renderer::~Renderer()
{
    // Cleanup fonts
    if (mTitleFont) {
        TTF_CloseFont(mTitleFont);
        mTitleFont = nullptr;
    }
    if (mMenuFont) {
        TTF_CloseFont(mMenuFont);
        mMenuFont = nullptr;
    }

    // Cleanup title texture
    if (mMainMenuTitle) {
        SDL_DestroyTexture(mMainMenuTitle);
        mMainMenuTitle = nullptr;
    }

    // Cleanup tile renderer
    if (mTileRenderer) {
        delete mTileRenderer;
        mTileRenderer = nullptr;
    }

    // Shutdown texture manager
    mTextureManager.Shutdown();

    // Cleanup SDL objects (but NOT SDL_Quit - that's handled by main)
    if (mRenderer) {
        SDL_DestroyRenderer(mRenderer);
        mRenderer = nullptr;
    }
    if (mWindow) {
        SDL_DestroyWindow(mWindow);
        mWindow = nullptr;
    }
}

bool Renderer::Init(const char* title, int width, int height)
{
    // --- SDL Init ---
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        DebugOverlay::Get().LogError(
            std::string("SDL_Init failed: ") + SDL_GetError()
        );
        return false;
    }

    // --- Window (Resizable) ---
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
        DebugOverlay::Get().LogError(
            std::string("SDL_CreateWindow failed: ") + SDL_GetError()
        );
        return false;
    }

    // --- Renderer ---
    mRenderer = SDL_CreateRenderer(
        mWindow,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!mRenderer)
    {
        DebugOverlay::Get().LogError(
            std::string("SDL_CreateRenderer failed: ") + SDL_GetError()
        );
        return false;
    }

    // Maintain logical resolution (800x600) even when window is resized
    SDL_RenderSetLogicalSize(mRenderer, 800, 600);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "2");   // better scaling quality

    // --- TextureManager ---
    if (!mTextureManager.Init(mRenderer))
    {
        DebugOverlay::Get().LogError("TextureManager Init failed");
        return false;
    }

    DebugOverlay::Get().LogInfo("TextureManager initialized");

    // --- TileRenderer ---
    mTileRenderer = new TileRenderer(mRenderer);

    // ------------------------------------------------------------------------
    // Load RendererConfig from JSON
    // ------------------------------------------------------------------------
    RendererConfig cfg =
        RendererConfigLoader::Load("../../Config/RendererConfig.json");

    // Log what we actually got
    DebugOverlay::Get().LogInfo(
        std::string("[Renderer] Config: tilesetKey='") + cfg.tilesetKey +
            "', tilesetPath='" + cfg.tilesetPath + "'"
    );

    // Validate config BEFORE touching TextureManager
    if (cfg.tilesetKey.empty() || cfg.tilesetPath.empty())
    {
        DebugOverlay::Get().LogError(
            "[Renderer] RendererConfig is missing tilesetKey or tilesetPath"
    );
        return false;
    }

    // Validate file existence
    if (!std::filesystem::exists(cfg.tilesetPath))
    {
        DebugOverlay::Get().LogError(
            std::string("[Renderer] Tileset file not found at runtime: '") +
            cfg.tilesetPath + "'"
        );
        return false;
    }

    // ------------------------------------------------------------------------
    // Tileset Loading (INTRODUCED SCRUM‑130)
    // ------------------------------------------------------------------------
    if (!mTextureManager.HasTexture(cfg.tilesetKey))
    {
        mTileset = mTextureManager.LoadTexture(cfg.tilesetKey, cfg.tilesetPath);
    }
    else
    {
        mTileset = mTextureManager.GetTexture(cfg.tilesetKey);
    }

    if (!mTileset)
    {
        DebugOverlay::Get().LogError(
            std::string("[Renderer] Failed to load tileset texture from '") +
            cfg.tilesetPath + "'"
        );
        return false;
    }


// ------------------------------------------------------------------------
// Entity Textures
// ------------------------------------------------------------------------
if (!mTextureManager.HasTexture("player"))
    mPlayerTexture = mTextureManager.LoadTexture("player", "assets/Sprites/player.png");
else
    mPlayerTexture = mTextureManager.GetTexture("player");

if (!mTextureManager.HasTexture("enemy_slime"))
    mEnemyTexture = mTextureManager.LoadTexture("enemy_slime", "assets/Sprites/enemy_slime.png");
else
    mEnemyTexture = mTextureManager.GetTexture("enemy_slime");

if (!mTextureManager.HasTexture("item_gold_small"))
    mItemTexture = mTextureManager.LoadTexture("item_gold_small", "assets/Sprites/item_gold_small.png");
else
    mItemTexture = mTextureManager.GetTexture("item_gold_small");

if (!mPlayerTexture || !mEnemyTexture || !mItemTexture)
{
    DebugOverlay::Get().LogError("Failed to load one or more entity textures");
    return false;
}


    DebugOverlay::Get().LogInfo("Renderer initialization complete");
    return true;
}

// ============================================================================
// Clear
// ============================================================================
void Renderer::Clear()
{
    SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, 255);
    SDL_RenderClear(mRenderer);
}

// ============================================================================
// Present
// ============================================================================
void Renderer::Present()
{
    SDL_RenderPresent(mRenderer);
}

// ============================================================================
// RenderTilemap
// ============================================================================
void Renderer::RenderTilemap(const Tilemap& map)
{
    if (!mTileRenderer || !mTileset)
        return;

    mTileRenderer->RenderTilemap(mTileset, map);
}

// ============================================================================
// RenderPlayer
// ============================================================================
void Renderer::RenderPlayer(const Player& player)
{
    if (!mPlayerTexture)
        return;

    AABB box = player.GetAABB();

    const int spriteW = 64;
    const int spriteH = 64;
    
    // Align the sprite to the physics box
    SDL_Rect rect{
        static_cast<int>(box.x + box.w * 0.5f - spriteW * 0.5f), // center on AABB
        static_cast<int>(box.y + box.h - spriteH),               // feet on ground
        spriteW,
        spriteH
    };

    // 
    SDL_RenderCopy(mRenderer, mPlayerTexture, nullptr, &rect);
}

// ============================================================================
// RenderEnemies
// ============================================================================
void Renderer::RenderEnemies(const std::vector<Enemy>& enemies)
{
    if (!mEnemyTexture)
        return;

    // scale to the dimensions of the sprite
    int spriteW = 0;
    int spriteH = 0;
    mTextureManager.QueryTextureSize("enemy_slime", spriteW, spriteH);

    for (const auto& enemy : enemies)
    {
        AABB box = enemy.GetAABB();

        SDL_Rect rect{
            static_cast<int>(box.x + box.w * 0.5f - spriteW * 0.5f), // center on AABB
            static_cast<int>(box.y + box.h - spriteH),               // feet on ground
            spriteW,
            spriteH
        };

        SDL_RenderCopy(mRenderer, mEnemyTexture, nullptr, &rect);
    }
}


// ============================================================================
// RenderItems
// ============================================================================
void Renderer::RenderItems(const std::vector<std::unique_ptr<Item>>& items)
{
    if (!mItemTexture)
        return;

    for (const auto& item : items)
    {
        AABB box = item->GetAABB();

        SDL_Rect rect{
            static_cast<int>(box.x),
            static_cast<int>(box.y),
            static_cast<int>(box.w),
            static_cast<int>(box.h)
        };

        SDL_RenderCopy(mRenderer, mItemTexture, nullptr, &rect);
    }
}

// ============================================================================
// GetSDLRenderer
// ============================================================================
SDL_Renderer* Renderer::GetSDLRenderer() const
{
    return mRenderer;
}

SDL_Window* Renderer::GetWindow() const
{
    return mWindow;
}

// ============================================================================
// LoadMenuFonts
// ============================================================================
bool Renderer::LoadMenuFonts()
{
    // Required include for SDL_ttf.h to be available
    
    // Load title font (48pt)
    mTitleFont = TTF_OpenFont("Assets/Fonts/Groovy Pixel Demo.ttf", 48);
    if (!mTitleFont) {
        DebugOverlay::Get().LogError(
            std::string("Failed to load title font: ") + TTF_GetError()
        );
        return false;
    }

    // Load menu font (24pt)
    mMenuFont = TTF_OpenFont("Assets/Fonts/Groovy Pixel Demo.ttf", 24);
    if (!mMenuFont) {
        DebugOverlay::Get().LogError(
            std::string("Failed to load menu font: ") + TTF_GetError()
        );
        return false;
    }

    // Create title texture upfront
    if (mTitleFont) {
        SDL_Color white = {255, 255, 255, 255};
        SDL_Surface* surface = TTF_RenderText_Solid(mTitleFont, "Dungeon Game", white);
        if (surface) {
            mMainMenuTitle = SDL_CreateTextureFromSurface(mRenderer, surface);
            SDL_FreeSurface(surface);
        } else {
            DebugOverlay::Get().LogError(
                std::string("Failed to render title text: ") + TTF_GetError()
            );
            return false;
        }
    }

    DebugOverlay::Get().LogInfo("Menu fonts loaded successfully");
    return true;
}

// ============================================================================
// RenderText
// ============================================================================
void Renderer::RenderText(const char* text, const char* fontKey, int x, int y, SDL_Color color)
{
    if (!text || !mRenderer) {
        return;
    }

    // Select font based on fontKey
    TTF_Font* font = nullptr;
    if (std::string(fontKey) == "title" && mTitleFont) {
        font = mTitleFont;
    } else if (std::string(fontKey) == "menu" && mMenuFont) {
        font = mMenuFont;
    } else {
        return;
    }

    SDL_Surface* surface = TTF_RenderText_Solid(font, text, color);
    if (surface) {
        SDL_Texture* texture = SDL_CreateTextureFromSurface(mRenderer, surface);
        if (texture) {
            SDL_Rect rect = {x, y, surface->w, surface->h};
            SDL_RenderCopy(mRenderer, texture, nullptr, &rect);
            SDL_DestroyTexture(texture);
        }
        SDL_FreeSurface(surface);
    }
}

// ============================================================================
// RenderMainMenu
// ============================================================================
void Renderer::RenderMainMenu(const MainMenuState* menuState)
{
    if (!menuState || !mRenderer) {
        return;
    }

    // Render title
    if (mMainMenuTitle) {
        int textW, textH;
        SDL_QueryTexture(mMainMenuTitle, nullptr, nullptr, &textW, &textH);
        SDL_Rect titleRect = {400 - textW / 2, 100, textW, textH};
        SDL_RenderCopy(mRenderer, mMainMenuTitle, nullptr, &titleRect);
    }

    // TODO: Render buttons - this will be called by MainMenuState
    // The buttons will be rendered through their own renderer methods
    // or through a dedicated RenderButtons method that takes button data
}
