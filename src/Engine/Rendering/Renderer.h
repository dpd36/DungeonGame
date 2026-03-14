#pragma once

#include <vector>
#include <memory>
#include <SDL2/SDL.h>

#include "Game/World/Tilemap.h"
#include "Engine/Rendering/TextureManager.h"

// Forward declarations to avoid circular includes
class TileRenderer;
class Player;
class Enemy;
class Item;

// ============================================================================
// Renderer (ENGINE/RENDERING)
// ----------------------------------------------------------------------------
// PURPOSE:
//   Centralized rendering system for the entire engine. Renderer owns the
//   SDL_Window, SDL_Renderer, TextureManager, and all rendering subsystems
//   (including TileRenderer). Game code interacts ONLY with Renderer and never
//   touches SDL directly.
//
// ARCHITECTURAL ROLE:
//   • Belongs to ENGINE/RENDERING.
//   • Game code NEVER touches SDL_Renderer or SDL_RenderCopy directly.
//   • Renderer owns all rendering subsystems (TileRenderer, TextureManager).
//   • Renderer exposes clean, high-level draw functions to the game layer.
//   • Renderer is the ONLY class allowed to access SDL_Renderer.
//
// RESPONSIBILITIES:
//   • Initialize SDL window + renderer.
//   • Clear and present the frame.
//   • Load and store all textures (tileset, player, enemy, item).
//   • Delegate tilemap drawing to TileRenderer.
//   • Render all game entities (player, enemies, items).
//   • Provide temporary SDL access for DebugOverlay.
//
// NON‑RESPONSIBILITIES (STRICT):
//   • No game logic.
//   • No physics or collision.
//   • No JSON parsing.
//   • No world modification.
//   • No asset ownership beyond textures.
//
// FUTURE EXTENSIONS (NOT IN SCRUM‑43):
//   • Camera transforms
//   • Culling
//   • Lighting / shaders
//   • UI rendering
//   • Sprite batching
//
// ============================================================================
class Renderer
{
public:
    Renderer();
    ~Renderer();

    // ------------------------------------------------------------------------
    // Initialization
    // ------------------------------------------------------------------------
    bool Init(const char* title, int width, int height);

    // ------------------------------------------------------------------------
    // Frame lifecycle
    // ------------------------------------------------------------------------
    void Clear();    // Begin frame
    void Present();  // End frame

    // ------------------------------------------------------------------------
    // Rendering entry points (GAME-LAYER API)
    // ------------------------------------------------------------------------
    void RenderTilemap(const Tilemap& map);
    void RenderPlayer(const Player& player);
    void RenderEnemies(const std::vector<Enemy>& enemies);
    void RenderItems(const std::vector<std::unique_ptr<Item>>& items);

    // ------------------------------------------------------------------------
    // Temporary escape hatch for DebugOverlay
    // ------------------------------------------------------------------------
    SDL_Renderer* GetSDLRenderer() const;   // ✔ declaration only

    // Accessor for TextureManager (rarely needed by game code)
    TextureManager& GetTextureManager() { return mTextureManager; }

private:
    // ------------------------------------------------------------------------
    // SDL core objects
    // ------------------------------------------------------------------------
    SDL_Window*   mWindow   = nullptr;
    SDL_Renderer* mRenderer = nullptr;

    // ------------------------------------------------------------------------
    // Rendering subsystems
    // ------------------------------------------------------------------------
    TextureManager mTextureManager;          // Loads and stores textures
    TileRenderer*  mTileRenderer = nullptr;  // Draws tilemaps (borrows mRenderer)

    // ------------------------------------------------------------------------
    // Textures owned by Renderer
    // ------------------------------------------------------------------------
    SDL_Texture* mTileset       = nullptr; // Tilemap tileset
    SDL_Texture* mPlayerTexture = nullptr; // Player sprite
    SDL_Texture* mEnemyTexture  = nullptr; // Enemy sprite
    SDL_Texture* mItemTexture   = nullptr; // Dropped item sprite
};
