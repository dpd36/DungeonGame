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
//   • Tile at (x,y) is drawn at pixel (x * tileWidth, y * tileHeight).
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
    const int tileW     = map.GetTileWidth();
    const int tileH     = map.GetTileHeight();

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
                    src = { 0, 0, tileW, tileH };
                    break;

                case TileType::Wall:
                    src = { tileW, 0, tileW, tileH };
                    break;

                default:
                    continue; // Unknown tile type — skip
            }

            // -------------------------------------------------------------
            // 2. Compute destination rectangle (WORLD COORDINATES)
            // -------------------------------------------------------------
            SDL_Rect dst{
                x * tileW,
                y * tileH,
                tileW,
                tileH
            };

            // -------------------------------------------------------------
            // 3. Issue the draw call
            // -------------------------------------------------------------
            SDL_RenderCopy(mRenderer, tileset, &src, &dst);
        }
    }
}
