#include "Engine/Rendering/TileRenderer.h"
#include <SDL2/SDL.h>
#include <iostream>

// ============================================================================
// TileRenderer::RenderTilemap
// ----------------------------------------------------------------------------
// PURPOSE:
//   Render the entire Tilemap using a tileset texture. This is the engine’s
//   low‑level tile drawing routine and is responsible for issuing
//   SDL_RenderCopy calls for each visible tile.
//
// RESPONSIBILITIES:
//   • Iterate through the tile grid (width × height).
//   • Read tile metadata from the Tilemap (read‑only).
//   • Skip TileType::Empty to avoid unnecessary draw calls.
//   • Select the correct source rectangle from the tileset based on TileType.
//   • Compute the destination rectangle in WORLD COORDINATES.
//   • Draw the tile using SDL_RenderCopy.
//
// WORLD COORDINATES (SCRUM‑43):
//   • No camera system yet — world space == screen space.
//   • Tile at (x,y) is drawn at pixel (x * tileSizePx, y * tileSizePx).
//   • Camera transforms will be added in a future sprint.
//
// ARCHITECTURAL CONSTRAINTS:
//   • Does NOT modify the Tilemap.
//   • Does NOT perform game logic or collision logic.
//   • Does NOT load textures (TextureManager owns all textures).
//   • Does NOT expose SDL to Game.cpp — Renderer owns the SDL_Renderer.
//   • Only performs rendering operations.
//
// FUTURE EXTENSIONS (NOT IN SCRUM‑43):
//   • Camera offset subtraction
//   • View frustum culling
//   • Animated tiles
//   • Autotiling / bitmasking
//
// ============================================================================
TileRenderer::TileRenderer(SDL_Renderer* renderer)
    : mRenderer(renderer)
{
}

void TileRenderer::RenderTilemap(SDL_Texture* tileset,
                                 const Tilemap& map)
{
    if (!mRenderer || !tileset)
        return;

    const int width     = map.GetWidth();
    const int height    = map.GetHeight();
    const int tileSize  = map.tileSizePx;

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            // Read the tile (Tile object, not TileType)
            const Tile& tile = map.GetTile(x, y);
            TileType type = tile.type;

            // Skip empty tiles entirely
            if (type == TileType::Empty)
                continue;

            // -------------------------------------------------------------
            // 1. Determine source rectangle in the tileset
            // -------------------------------------------------------------
            SDL_Rect src{};

            switch (type)
            {
                case TileType::Floor:
                    src = { 0, 0, tileSize, tileSize };
                    break;

                case TileType::Wall:
                    src = { tileSize, 0, tileSize, tileSize };
                    break;

                default:
                    // Unknown or unimplemented tile type — skip
                    continue;
            }

            // -------------------------------------------------------------
            // 2. Compute destination rectangle (WORLD COORDINATES)
            // -------------------------------------------------------------
            SDL_Rect dst{
                x * tileSize,
                y * tileSize,
                tileSize,
                tileSize
            };

            // -------------------------------------------------------------
            // 3. Issue the draw call
            // -------------------------------------------------------------
            SDL_RenderCopy(mRenderer, tileset, &src, &dst);
        }
    }
}