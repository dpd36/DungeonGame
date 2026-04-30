#pragma once

/**
 * ============================================================================
 * @file Tilemap.h
 * @brief Runtime multi‑layer tilemap storing tile IDs (flattened 1D arrays).
 *
 * OVERVIEW
 * --------
 * Tilemap is a pure runtime structure. It stores tile IDs in a multi‑layer
 * grid, where each layer is flattened into a 1D array for cache‑friendly
 * iteration and fast access.
 *
 * Tilemap performs:
 *   • 2D → 1D flattening of ChunkTemplate layers
 *   • Safe tile access (bounds‑checked)
 *   • Storage of tile dimensions and world offset
 *   • Storage of tilesetId (numeric reference assigned by ChunkTemplate)
 *
 * Tilemap does NOT:
 *   • Load files (SystemLoader handles all file I/O)
 *   • Parse JSON
 *   • Perform spawning logic (GameLoader + SpawnConductor handle PMMMXX)
 *   • Perform collision or rendering
 *
 * Tileset Lookup
 * --------------
 * Tilemap does NOT own or load tileset resources.
 * Rendering and collision systems retrieve tileset texture + metadata via:
 *
 *   • TilesetRegistry::GetTexture(tilesetId)
 *   • TilesetRegistry::GetMetadata(tilesetId)
 *
 * ============================================================================
 */

#include <vector>
#include <string>
#include <cstddef>

#include "Game/World/ChunkTemplate.h"

namespace Game
{

class Tilemap
{
public:
    using TransitionMarker = Game::TransitionMarker;

    struct Layer
    {
        std::string name;
        std::vector<int> tiles;   ///< 1D array: index = y * width + x
    };

public:
    Tilemap()
        : m_width(0)
        , m_height(0)
        , m_tileWidth(0)
        , m_tileHeight(0)
        , tilesetId(0)
    {
        // Just an empty, tilemap.
    };

    Tilemap(int width, int height, int tileWidth, int tileHeight);

    Tilemap(const Tilemap&) = default;

    Tilemap& operator=(const Tilemap& other)
    {
        if (this == &other)
            return *this;

        m_width      = other.m_width;
        m_height     = other.m_height;
        m_tileWidth  = other.m_tileWidth;
        m_tileHeight = other.m_tileHeight;

        worldX = other.worldX;
        worldY = other.worldY;

        tilesetId = other.tilesetId;
        exits = other.exits;
        entrances = other.entrances;
        playerSpawnPoints = other.playerSpawnPoints;

        m_layers = other.m_layers;

        return *this;
    }

    // -------------------------------------------------------------------------
    // Dimensions
    // -------------------------------------------------------------------------
    int GetWidth()      const noexcept { return m_width; }
    int GetHeight()     const noexcept { return m_height; }
    int GetTileWidth()  const noexcept { return m_tileWidth; }
    int GetTileHeight() const noexcept { return m_tileHeight; }

    // -------------------------------------------------------------------------
    // World offset (assigned by WorldGrid)
    // -------------------------------------------------------------------------
    int worldX = 0;
    int worldY = 0;

    // -------------------------------------------------------------------------
    // Tileset reference (numeric ID assigned by ChunkTemplate)
    // -------------------------------------------------------------------------
    int tilesetId = 0;

    // -------------------------------------------------------------------------
    // Authored chunk transition markers
    // -------------------------------------------------------------------------
    std::vector<TransitionMarker> exits;
    std::vector<TransitionMarker> entrances;

    // -------------------------------------------------------------------------
    // Authored player spawn points (chunk-local tile coordinates)
    // -------------------------------------------------------------------------
    std::vector<PlayerSpawnPoint> playerSpawnPoints;

    // -------------------------------------------------------------------------
    // Layer management
    // -------------------------------------------------------------------------
    void AddLayer(const std::string& name);
    void AddLayerFromTemplate(const ChunkTemplate::Layer& src);
    void LoadLayersFromTemplate(const std::vector<ChunkTemplate::Layer>& layers);

    std::size_t GetLayerCount() const noexcept { return m_layers.size(); }

    const Layer& GetLayer(std::size_t index) const;
    Layer&       GetLayer(std::size_t index);

    // -------------------------------------------------------------------------
    // Tile access
    // -------------------------------------------------------------------------
    bool IsInBounds(int x, int y) const noexcept;

    int  GetTileID(std::size_t layerIndex, int x, int y) const noexcept;
    void SetTileID(std::size_t layerIndex, int x, int y, int id) noexcept;

private:
    int m_width;
    int m_height;
    int m_tileWidth;
    int m_tileHeight;

    std::vector<Layer> m_layers;
};

} // namespace Game
