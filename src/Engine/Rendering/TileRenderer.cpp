/**
 * ============================================================================
 * @file TileRenderer.cpp
 * @brief Low-level tile rendering subsystem for drawing Tilemap layers.
 *
 * OVERVIEW
 * --------
 * TileRenderer draws individual Tilemap layers using a tileset texture resolved
 * through TilesetRegistry. It slices tiles from the tileset based on tile IDs
 * and draws them at world-space coordinates adjusted by camera + parallax.
 *
 * SCRUM‑239 COMPLIANCE
 * --------------------
 * TileRenderer no longer renders all layers or iterates by index.
 * Instead, RendererSystem calls:
 *
 *      RenderTileLayer(world, layerId, camX, camY, parallaxX, parallaxY)
 *
 * TileRenderer:
 *   • Finds the matching Tilemap layer by name
 *   • Renders ONLY that layer
 *   • Applies parallax to camera offset
 *   • Does NOT determine ordering (LayerRegistry owns that)
 *
 * TILEMETADATA INTEGRATION
 * ------------------------
 * TileRenderer now supports per-tile UV overrides via TileMetadataRegistry.
 * This enables:
 *   • background tiles (e.g., ID 31 → same art as ID 1)
 *   • aliasing multiple tile IDs to the same PNG tile
 *   • separating tile *meaning* from tile *art*
 *
 * Behavior:
 *   sheetIndex = (tileID - 1) unless metadata.uvIndex >= 0
 *
 * ============================================================================
 */

#include "TileRenderer.h"
#include <SDL2/SDL_render.h>
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include "Game/World/Tilemap.h"
#include "Game/World/WorldGrid.h"
#include "Game/World/TileMetadataRegistry.h"   // <-- REQUIRED FOR uvIndex
#include "Game/World/Lightmap.h"

#include <optional>

namespace Game
{
constexpr int kZLayerStrideTiles = 200;

// ============================================================================
// Internal helper: find tilemap layer index by name
// ============================================================================
namespace
{
    std::optional<std::size_t> FindLayerIndexByName(const Tilemap& map,
                                                    const std::string& layerName)
    {
        const std::size_t count = map.GetLayerCount();
        for (std::size_t i = 0; i < count; ++i)
        {
            if (map.GetLayer(i).name == layerName)
                return i;
        }
        return std::nullopt;
    }

    Uint8 LightValueToColorMod(float lightValue)
    {
        if (lightValue < 0.0f)
            lightValue = 0.0f;

        if (lightValue > 1.0f)
            lightValue = 1.0f;

        return static_cast<Uint8>(lightValue * 255.0f);
    }
}

// ============================================================================
// Constructor
// ============================================================================
TileRenderer::TileRenderer(SDL_Renderer* renderer)
    : mRenderer(renderer)
{
}

void TileRenderer::SetLightmap(const Lightmap* lightmap)
{
    m_lightmap = lightmap;
}

// ============================================================================
// RenderTileLayer (world-level)
// ============================================================================
void TileRenderer::RenderTileLayer(const WorldGrid& world,
                                   const std::string& layerId,
                                   int cameraX,
                                   int cameraY,
                                   float parallaxX,
                                   float parallaxY,
                                   WorldProjection projection,
                                   int activeNodeWorldTileZ)
{
    auto& overlay = DebugOverlay::Get();

    if (!mRenderer)
    {
        overlay.LogError("Rendering", "TileRenderer: mRenderer is NULL.");
        return;
    }

    const int chunksX = world.GetChunkCountX();
    const int chunksY = world.GetChunkCountY();

    for (int cy = 0; cy < chunksY; ++cy)
    {
        for (int cx = 0; cx < chunksX; ++cx)
        {
            const Tilemap* map = world.GetChunk(cx, cy);
            if (!map)
                continue;

            RenderTileLayer(*map,
                            layerId,
                            cameraX,
                            cameraY,
                            parallaxX,
                            parallaxY,
                            projection,
                            activeNodeWorldTileZ);
        }
    }
}

// ============================================================================
// RenderTileLayer (Tilemap-level)
// ============================================================================
void TileRenderer::RenderTileLayer(const Tilemap& map,
                                   const std::string& layerId,
                                   int cameraX,
                                   int cameraY,
                                   float parallaxX,
                                   float parallaxY,
                                   WorldProjection projection,
                                   int activeNodeWorldTileZ)
{
    auto& overlay = DebugOverlay::Get();


    // -------------------------------------------------------------------------
    // Resolve tileset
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

    // Cache tile size for debug systems (e.g., lighting overlay)
    m_tileWidth  = tileW;
    m_tileHeight = tileH;
    
    const int cols  = tileset->columns;

    const int mapWidth  = map.GetWidth();
    const int mapHeight = map.GetHeight();

    const int baseWorldX = map.worldX;
    const int baseWorldY = map.worldY;
    const int projectedZBaseX = activeNodeWorldTileZ * kZLayerStrideTiles * tileW;

    // -------------------------------------------------------------------------
    // Find the specific layer inside this Tilemap
    // -------------------------------------------------------------------------
    auto layerIndexOpt = FindLayerIndexByName(map, layerId);
    if (!layerIndexOpt.has_value())
        return;

    const std::size_t layerIndex = *layerIndexOpt;

    // -------------------------------------------------------------------------
    // Apply parallax to camera
    // -------------------------------------------------------------------------
    const int parallaxCamX = static_cast<int>(cameraX * parallaxX);
    const int parallaxCamY = static_cast<int>(cameraY * parallaxY);

    // -------------------------------------------------------------------------
    // Render all tiles in this layer
    // -------------------------------------------------------------------------
    for (int y = 0; y < mapHeight; ++y)
    {
        for (int x = 0; x < mapWidth; ++x)
        {
            const int tileID = map.GetTileID(layerIndex, x, y);
            if (tileID <= 0)
                continue;

            // ---------------------------------------------------------------------
            // Lookup TileMetadata to get uvIndex override
            // ---------------------------------------------------------------------
            const TileMetadata* meta = TileMetadataRegistry::Get(tileID);
            if (!meta)
            {
                overlay.LogError("Rendering",
                    "TileRenderer: Missing metadata for tile ID " + std::to_string(tileID));
                continue;
            }

            // Default mapping: tileID → (tileID - 1)
            int sheetIndex = tileID - 1;

            // Override if metadata defines a UV index
            if (meta->uvIndex >= 0)
                sheetIndex = meta->uvIndex -1;

            const std::size_t tileCount = tileset->GetTileCount();
            if (sheetIndex < 0 || sheetIndex >= static_cast<int>(tileCount))
            {
                overlay.LogError(
                    "Rendering",
                    "TileRenderer: Invalid sheetIndex " + std::to_string(sheetIndex) +
                    " for tile ID " + std::to_string(tileID)
                );
                continue;
            }

            // -------------------------------------------------------------
            // Source rect (slice from tileset)
            // -------------------------------------------------------------
            const int srcCol = sheetIndex % cols;
            const int srcRow = sheetIndex / cols;

            SDL_Rect src{
                srcCol * tileW,
                srcRow * tileH,
                tileW,
                tileH
            };

            // -------------------------------------------------------------
            // Destination rect (world → screen)
            // -------------------------------------------------------------
            SDL_Rect dst{};
            if (projection == WorldProjection::ZY)
            {
                dst.x = projectedZBaseX + x * tileW - parallaxCamX;
                dst.y = baseWorldY + y * tileH - parallaxCamY;
                dst.w = tileW;
                dst.h = tileH;
            }
            else
            {
                dst.x = baseWorldX + x * tileW - parallaxCamX;
                dst.y = baseWorldY + y * tileH - parallaxCamY;
                dst.w = tileW;
                dst.h = tileH;
            }

            // -------------------------------------------------------------
            // Lighting tint
            //
            // Lighting is sampled in world/tile space so it stays locked to
            // the map when the camera moves. TileRenderer only consumes the
            // Lightmap; light calculation happens in LightingSystem.
            // -------------------------------------------------------------
            const int worldTileX = (baseWorldX / tileW) + x;
            const int worldTileY = (baseWorldY / tileH) + y;

            const float lightValue =
                m_lightmap ? m_lightmap->Get(worldTileX, worldTileY) : 1.0f;

            const Uint8 colorMod = LightValueToColorMod(lightValue);

            SDL_SetTextureColorMod(texture, colorMod, colorMod, colorMod);
            SDL_RenderCopy(mRenderer, texture, &src, &dst);
        }
    }

    // Restore texture modulation so later rendering using the same texture
    // is not accidentally affected by tile lighting.
    SDL_SetTextureColorMod(texture, 255, 255, 255);
}

} // namespace Game