#include "TileRenderer.h"

// ============================================================================
// RenderTilemap
// ----------------------------------------------------------------------------
// PURPOSE:
//   Render the entire tilemap using a tileset texture. This function is the
//   lowest-level tile drawing routine in the engine and is responsible for
//   issuing SDL_RenderCopy calls for each tile.
//
// RESPONSIBILITIES:
//   • Loop through the tilemap grid (width × height).
//   • Skip empty tiles to avoid unnecessary draw calls.
//   • Determine the correct source rectangle in the tileset based on TileType.
//   • Compute the destination rectangle in WORLD COORDINATES.
//   • Draw the tile using SDL_RenderCopy.
//
// WHAT "WORLD COORDINATES" MEANS (SCRUM‑43):
//   • No camera yet — world space == screen space.
//   • Tile at (x,y) is drawn at pixel (x * tileSize, y * tileSize).
//   • Camera offset will be added in a future task.
//
// ARCHITECTURAL CONSTRAINTS:
//   • This function must NOT modify the Tilemap.
//   • This function must NOT perform game logic.
//   • This function must NOT load textures (TextureManager does that).
//   • This function must NOT access SDL directly outside Engine/Rendering.
//
// FUTURE WORK (NOT IN THIS TASK):
//   • Camera transforms
//   • Culling
//   • Animated tiles
//   • Autotiling
//
// ============================================================================
void TileRenderer::RenderTilemap(SDL_Renderer* renderer,
                                 SDL_Texture* tileset,
                                 const Tilemap& map,
                                 int tileSize)
{
    if (!renderer || !tileset)
        return;

    const int width  = map.GetWidth();
    const int height = map.GetHeight();

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            TileType type = map.GetTile(x, y);

            // Skip empty tiles entirely
            if (type == TileType::Empty)
                continue;

            // -------------------------------------------------------------
            // 1. Determine source rectangle (which tile in the tileset)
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
                    continue;
            }

            // -------------------------------------------------------------
            // 2. Compute destination rectangle (WORLD COORDS FOR NOW)
            //
            // World coordinate = tile index × tile size
            //
            // Example:
            //   tileSize = 32
            //   tile at (5,3) → pixel (160, 96)
            //
            // No camera offset yet — that comes in a later task.
            // -------------------------------------------------------------
            SDL_Rect dst;
            dst.x = x * tileSize;
            dst.y = y * tileSize;
            dst.w = tileSize;
            dst.h = tileSize;

            // -------------------------------------------------------------
            // 3. Draw the tile
            // -------------------------------------------------------------
            SDL_RenderCopy(renderer, tileset, &src, &dst);
        }
    }
}
