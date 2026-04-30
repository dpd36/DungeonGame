#pragma once

/**
 * ============================================================================
 * @file TileRenderer.h
 * @brief Low-level tile rendering subsystem owned by RendererSystem.
 *
 * OVERVIEW
 * --------
 * TileRenderer draws *individual Tilemap layers* using a tileset texture
 * resolved through TilesetRegistry. It performs world→screen coordinate
 * conversion using camera + parallax and slices tiles from the tileset
 * according to Tileset metadata.
 *
 * SCRUM‑239 COMPLIANCE
 * --------------------
 * TileRenderer no longer renders all layers or determines ordering.
 * RendererSystem drives the unified render pipeline and calls:
 *
 *      RenderTileLayer(world, layerId, camX, camY, parallaxX, parallaxY)
 *
 * TileRenderer:
 *   • Finds the matching Tilemap layer by name
 *   • Renders ONLY that layer
 *   • Applies parallax to camera offset
 *   • Does NOT determine ordering (LayerRegistry owns that)
 *
 * RESPONSIBILITIES
 * ----------------
 * • Render a single Tilemap layer by name
 * • Convert tile coordinates to pixel coordinates
 * • Apply camera + parallax offset
 * • Validate tileset metadata and tile IDs
 * • Slice tiles from tileset texture
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Texture ownership (TextureManager)
 * • Sprite/entity rendering (RendererSystem)
 * • JSON loading or map parsing (SystemLoader + TilemapLoader)
 * • Layer ordering (LayerRegistry)
 *
 * ============================================================================
 */

#include <SDL.h>
#include <string>

namespace Game
{
    class WorldGrid;
    class Tilemap;
    class Lightmap;

    enum class WorldProjection
    {
        XY,
        ZY
    };

    class TileRenderer
    {
    public:
        explicit TileRenderer(SDL_Renderer* renderer);

        /**
         * @brief Get last-used tile width from Tilemap rendering.
         */
        int GetTileWidth() const { return m_tileWidth; }
    
        /**
         * @brief Get last-used tile height from Tilemap rendering.
         */
        int GetTileHeight() const { return m_tileHeight; }

        /**
         * @brief Attach a read-only Lightmap used to tint tile rendering.
         *
         * TileRenderer does not own or modify the Lightmap.
         * If nullptr, tiles render at full brightness.
         */
        void SetLightmap(const Lightmap* lightmap);


        /**
         * @brief Render a single tile layer across all chunks in the world.
         *
         * RendererSystem calls this once per layer in LayerRegistry order.
         *
         * @param world      WorldGrid containing Tilemap chunks
         * @param layerId    Name of the layer to render (e.g. "background")
         * @param cameraX    Camera top-left X in world space
         * @param cameraY    Camera top-left Y in world space
         * @param parallaxX  Parallax multiplier for X axis
         * @param parallaxY  Parallax multiplier for Y axis
         */
        void RenderTileLayer(const WorldGrid& world,
                             const std::string& layerId,
                             int cameraX,
                             int cameraY,
                             float parallaxX,
                             float parallaxY,
                             WorldProjection projection = WorldProjection::XY,
                             int activeNodeWorldTileZ = 0);

        /**
         * @brief Render a single tile layer inside a specific Tilemap chunk.
         *
         * Called internally by the world-level RenderTileLayer().
         *
         * @param map        Tilemap chunk
         * @param layerId    Name of the layer to render
         * @param cameraX    Camera top-left X in world space
         * @param cameraY    Camera top-left Y in world space
         * @param parallaxX  Parallax multiplier for X axis
         * @param parallaxY  Parallax multiplier for Y axis
         */
        void RenderTileLayer(const Tilemap& map,
                             const std::string& layerId,
                             int cameraX,
                             int cameraY,
                             float parallaxX,
                             float parallaxY,
                             WorldProjection projection = WorldProjection::XY,
                             int activeNodeWorldTileZ = 0);

    private:
        SDL_Renderer*    mRenderer = nullptr;     ///< Borrowed, not owned
        const Lightmap*  m_lightmap = nullptr;    ///< Borrowed, read-only

        // ---------------------------------------------------------------------
        // Cached tile dimensions (from last rendered Tilemap)
        // ---------------------------------------------------------------------
        int m_tileWidth  = 0;
        int m_tileHeight = 0;
    };

} // namespace Game