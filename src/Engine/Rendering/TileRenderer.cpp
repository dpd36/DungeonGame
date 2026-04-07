/**
 * ============================================================================
 * @file TileRenderer.cpp
 * @brief Low-level tile rendering subsystem for drawing Tilemap layers.
 *
 * OVERVIEW
 * --------
 * TileRenderer draws each layer of a Tilemap using a tileset texture. It
 * computes source rectangles from tile IDs and Tileset metadata, then draws
 * tiles at world-space positions adjusted by the camera offset.
 *
 * TileRenderer now resolves the tileset texture and metadata using
 * map.tilesetId via TilesetRegistry. No file paths or external texture
 * references are used.
 *
 * ============================================================================
 */

#include "Engine/Rendering/TileRenderer.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/DebugSystem/DebugOverlay.h"

namespace Game
{

TileRenderer::TileRenderer(SDL_Renderer* renderer)
    : mRenderer(renderer)
{
}

// ----------------------------------------------------------------------------
// RenderTilemap
// ----------------------------------------------------------------------------
void TileRenderer::RenderTilemap(const Tilemap& map,
                                 int cameraX,
                                 int cameraY)
{
    auto& overlay = DebugOverlay::Get();

    // -------------------------------------------------------------------------
    // Validate renderer
    // -------------------------------------------------------------------------
    if (!mRenderer)
    {
        overlay.LogError("Rendering", "TileRenderer: mRenderer is NULL.");
        return;
    }

    // -------------------------------------------------------------------------
    // Resolve tileset from TilesetRegistry
    // -------------------------------------------------------------------------
    const int tilesetId = map.tilesetId;

    SDL_Texture* texture = nullptr;
    const Tileset* tileset = nullptr;

    try
    {
        texture = TilesetRegistry::GetTexture(tilesetId);
        tileset = &TilesetRegistry::GetMetadata(tilesetId);
    }
    catch (const std::exception& e)
    {
        overlay.LogError("Rendering",
                         "TileRenderer: Failed to resolve tileset ID " +
                         std::to_string(tilesetId) + " (" + e.what() + ")");
        return;
    }

    if (!tileset->IsValid())
    {
        overlay.LogError("Rendering",
                         "TileRenderer: Invalid tileset metadata for ID " +
                         std::to_string(tilesetId));
        return;
    }

    // -------------------------------------------------------------------------
    // Extract tileset metadata
    // -------------------------------------------------------------------------
    const int tileW = tileset->tileWidth;
    const int tileH = tileset->tileHeight;
    const int cols  = tileset->columns;

    int texW = 0, texH = 0;
    SDL_QueryTexture(texture, nullptr, nullptr, &texW, &texH);

    if (texW < tileW || texH < tileH)
    {
        overlay.LogError("Rendering",
                         "TileRenderer: Tileset texture smaller than tile size.");
        return;
    }

    const int mapWidth  = map.GetWidth();
    const int mapHeight = map.GetHeight();

    const int baseWorldX = map.worldX;
    const int baseWorldY = map.worldY;

    const std::size_t layerCount = map.GetLayerCount();

    // -------------------------------------------------------------------------
    // Render each layer in order
    // -------------------------------------------------------------------------
    for (std::size_t layerIndex = 0; layerIndex < layerCount; ++layerIndex)
    {
        for (int y = 0; y < mapHeight; ++y)
        {
            for (int x = 0; x < mapWidth; ++x)
            {
                const int tileID = map.GetTileID(layerIndex, x, y);

                // 0 = air → skip
                if (tileID <= 0)
                    continue;

                // Shift IDs down by 1 to match PNG indexing
                const int sheetIndex = tileID - 1;

                const std::size_t tileCount = tileset->GetTileCount();
                if (sheetIndex < 0 || sheetIndex >= static_cast<int>(tileCount))
                {
                    overlay.LogError(
                        "Rendering",
                        "TileRenderer: Invalid tile ID " + std::to_string(tileID) +
                        " at (" + std::to_string(x) + "," + std::to_string(y) + ")"
                    );
                    continue;
                }

                // -------------------------------------------------------------
                // Compute source rect (tile slicing)
                // -------------------------------------------------------------
                const int srcCol = static_cast<int>(sheetIndex % cols);
                const int srcRow = static_cast<int>(sheetIndex / cols);

                SDL_Rect src{
                    srcCol * tileW,
                    srcRow * tileH,
                    tileW,
                    tileH
                };

                // -------------------------------------------------------------
                // Compute destination rect (world → screen)
                // -------------------------------------------------------------
                SDL_Rect dst{
                    baseWorldX + x * tileW - cameraX,
                    baseWorldY + y * tileH - cameraY,
                    tileW,
                    tileH
                };

                SDL_RenderCopy(mRenderer, texture, &src, &dst);
            }
        }
    }
}

} // namespace Game
