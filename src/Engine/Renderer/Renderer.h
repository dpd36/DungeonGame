#pragma once
#include <SDL.h>
#include "Tilemap.h"        // Game/World
#include "TextureManager.h" // Engine/Rendering

// ============================================================================
// TileRenderer
// ----------------------------------------------------------------------------
// RESPONSIBILITIES:
//   • Render the entire tilemap to the screen using a tileset texture.
//   • Convert tilemap grid coordinates (x,y) into WORLD-SPACE pixel positions.
//   • Select the correct source rectangle from the tileset based on TileType.
//   • Issue SDL_RenderCopy calls for each visible tile.
//
// ARCHITECTURAL NOTES:
//   • This class belongs to ENGINE/RENDERING.
//   • Game code must NEVER call SDL_RenderCopy directly.
//   • TileRenderer performs NO game logic, NO physics, NO JSON parsing.
//   • TileRenderer does NOT own textures — TextureManager owns all textures.
//   • TileRenderer does NOT modify the Tilemap — it is read-only.
//
// FUTURE EXTENSIONS (NOT IN SCRUM‑43):
//   • Camera transforms (subtract camera.x, camera.y from world coords)
//   • Culling (skip tiles outside the viewport)
//   • Animated tiles / autotiling
//   • Lighting passes or shader-based rendering
//
// CURRENT LIMITATIONS (SCRUM‑43):
//   • Renders the full map every frame (no optimization).
//   • Uses world coordinates directly (no camera offset).
//   • Hardcoded TileType → srcRect mapping.
//
// ============================================================================
class TileRenderer
{
public:
    // RenderTilemap
    // ------------------------------------------------------------------------
    // Draws the entire tilemap using the provided SDL renderer and tileset.
    //
    // PARAMETERS:
    //   renderer  - SDL_Renderer used for drawing (owned by Engine::Renderer)
    //   tileset   - SDL_Texture containing the tile spritesheet
    //   map       - Tilemap containing tile types in a 2D grid
    //   tileSize  - Pixel size of each tile (default: 32x32)
    //
    // BEHAVIOR:
    //   • Iterates through every tile in the map.
    //   • Skips TileType::Empty.
    //   • Computes destination rect in WORLD COORDINATES:
    //         dest.x = x * tileSize
    //         dest.y = y * tileSize
    //   • Calls SDL_RenderCopy(renderer, tileset, &srcRect, &destRect)
    //
    // ------------------------------------------------------------------------
    static void RenderTilemap(SDL_Renderer* renderer,
                              SDL_Texture* tileset,
                              const Tilemap& map,
                              int tileSize = 32);
};
