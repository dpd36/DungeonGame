#pragma once
#include <SDL.h>

#include "Game/World/Tilemap.h"
#include "Engine/Rendering/Renderer.h"
#include "Game/Player/Player.h"
#include "Game/Systems/Enemy/Enemy.h"
#include "Game/Systems/Item/Item.h"

// ============================================================================
// TileRenderer
// ----------------------------------------------------------------------------
// PURPOSE:
//   Low-level tile rendering subsystem owned by Renderer. Responsible for
//   drawing Tilemap data using a tileset texture.
//
// ARCHITECTURAL ROLE:
//   • Belongs to ENGINE/RENDERING.
//   • Game code never touches SDL_RenderCopy directly.
//   • Renderer owns the SDL_Renderer and delegates tile drawing here.
//   • TileRenderer is READ-ONLY with respect to Tilemap.
//
// RESPONSIBILITIES:
//   • Convert tile grid coordinates (x,y) into world-space pixel positions.
//   • Select the correct source rectangle from the tileset based on TileType.
//   • Issue SDL_RenderCopy calls for each visible tile.
//
// NON‑RESPONSIBILITIES (STRICT):
//   • No game logic.
//   • No physics or collision.
//   • No JSON loading or map parsing.
//   • No texture ownership (TextureManager owns textures).
//   • No camera transforms (future sprint).
//
// FUTURE EXTENSIONS (NOT IN SCRUM‑43):
//   • Camera offset subtraction
//   • View frustum culling
//   • Animated tiles
//   • Autotiling / bitmasking
//
// ============================================================================
class TileRenderer
{
public:
    // ------------------------------------------------------------------------
    // Constructor
    // ------------------------------------------------------------------------
    // Renderer owns the SDL_Renderer and passes it here.
    // TileRenderer does NOT own this pointer.
    explicit TileRenderer(SDL_Renderer* renderer);

    // ------------------------------------------------------------------------
    // RenderTilemap
    // ------------------------------------------------------------------------
    // Draws the entire tilemap using the provided tileset texture.
    //
    // PARAMETERS:
    //   tileset - SDL_Texture containing the tile spritesheet
    //   map     - Tilemap containing tile types and tileSizePx
    //
    // BEHAVIOR:
    //   • Iterates through the tile grid.
    //   • Skips TileType::Empty.
    //   • Computes world-space destination rectangles.
    //   • Issues SDL_RenderCopy for each visible tile.
    //
    void RenderTilemap(SDL_Texture* tileset,
                       const Tilemap& map);

private:
    SDL_Renderer* mRenderer; // Borrowed from Renderer (not owned)
};
