#pragma once

/**
 * ============================================================================
 * @file TileRenderer.h
 * @brief Low-level tile rendering subsystem owned by Renderer.
 *
 * OVERVIEW
 * --------
 * TileRenderer draws Tilemap layers using a tileset texture. It performs
 * world→screen coordinate conversion using the camera offset and slices the
 * tileset texture according to Tileset metadata.
 *
 * TileRenderer now uses a numeric tilesetId stored in Tilemap. The actual
 * SDL_Texture* and metadata are retrieved from TilesetRegistry at render time.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Draw Tilemap layers in correct world-space order
 * • Convert tile coordinates to pixel coordinates
 * • Apply camera offset
 * • Validate tileset metadata and tile IDs
 *
 * NON-RESPONSIBILITIES
 * ---------------------
 * • Texture ownership (TextureManager)
 * • Animation or sprite rendering (RendererSystem)
 * • JSON loading or map parsing (TilemapLoader)
 *
 * ============================================================================
 */

#include <SDL.h>
#include "Game/World/Tilemap.h"
#include "Engine/Resources/Tileset.h"

namespace Game
{

class TileRenderer
{
public:
    explicit TileRenderer(SDL_Renderer* renderer);

    /**
     * @brief Render all layers of a Tilemap.
     *
     * The tileset texture + metadata are resolved internally using
     * map.tilesetId and TilesetRegistry. The caller does not supply textures.
     *
     * @param map      Tilemap to render
     * @param cameraX  Camera offset in pixels (x-axis)
     * @param cameraY  Camera offset in pixels (y-axis)
     */
    void RenderTilemap(const Tilemap& map,
                       int cameraX,
                       int cameraY);

private:
    SDL_Renderer* mRenderer = nullptr; ///< Borrowed, not owned
};

} // namespace Game
