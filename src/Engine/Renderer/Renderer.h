#pragma once
#include <SDL.h>
#include "Tilemap.h"          // Game/World data (read-only)
#include "TextureManager.h"   // Engine/Rendering
#include "TileRenderer.h"     // Engine/Rendering subsystem

// ============================================================================
// Renderer
// ----------------------------------------------------------------------------
// PURPOSE:
//   High-level rendering system for the engine. Owns the SDL_Renderer and
//   delegates tile rendering to TileRenderer.
//
// ARCHITECTURAL ROLE:
//   • Belongs to ENGINE/RENDERING.
//   • Game code NEVER touches SDL_Renderer or SDL_RenderCopy directly.
//   • Renderer owns all rendering subsystems (TileRenderer, TextureManager).
//   • Renderer exposes clean, high-level draw functions to the game layer.
//
// RESPONSIBILITIES:
//   • Initialize SDL window + renderer.
//   • Clear and present the frame.
//   • Load and store the tileset texture.
//   • Delegate tilemap drawing to TileRenderer.
//   • Keep SDL hidden from Game.cpp.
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

    // Initialize SDL window + renderer
    bool Init(const char* title, int width, int height);

    // Frame control
    void Clear();
    void Present();

    // High-level tilemap rendering entry point
    void RenderTilemap(const Tilemap& map);

    // Accessor for TextureManager (loading tileset, etc.)
    TextureManager& GetTextureManager() { return mTextureManager; }

private:
    SDL_Window*   mWindow       = nullptr;
    SDL_Renderer* mRenderer     = nullptr;

    TextureManager mTextureManager;  // Owns textures
    TileRenderer*  mTileRenderer = nullptr; // Subsystem (borrows mRenderer)

    SDL_Texture*   mTileset     = nullptr;  // Loaded by TextureManager
};

