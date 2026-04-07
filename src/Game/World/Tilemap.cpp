#include "Game/World/Tilemap.h"
#include "Game/World/ChunkTemplate.h"
#include <stdexcept>

/**
 * ============================================================================
 * @file Tilemap.cpp
 * @brief Implementation of runtime tilemap storage.
 *
 * OVERVIEW
 * --------
 * Tilemap is a pure runtime container. It performs:
 *   • no file I/O
 *   • no spawn logic
 *   • no rendering logic
 *
 * Tilemap stores:
 *   • width / height
 *   • tileWidth / tileHeight
 *   • flattened tile layers
 *   • a numeric tilesetId assigned by ChunkTemplate
 *
 * Tileset lookup (texture + metadata) is now performed by:
 *   • TileRenderer      → TilesetRegistry::GetTexture()
 *   • TilemapCollision  → TilesetRegistry::GetMetadata()
 *
 * Tilemap itself does NOT load or own tileset resources.
 * ============================================================================
 */

namespace Game
{

// ----------------------------------------------------------------------------
// Constructor
// ----------------------------------------------------------------------------
Tilemap::Tilemap(int width, int height, int tileWidth, int tileHeight)
    : m_width(width)
    , m_height(height)
    , m_tileWidth(tileWidth)
    , m_tileHeight(tileHeight)
    , tilesetId(0)   // ensure default initialization
{
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("Tilemap: Invalid dimensions.");

    if (tileWidth <= 0 || tileHeight <= 0)
        throw std::invalid_argument("Tilemap: Invalid tile size.");
}

// ----------------------------------------------------------------------------
// AddLayer (empty layer, filled with zeros)
// ----------------------------------------------------------------------------
void Tilemap::AddLayer(const std::string& name)
{
    Layer layer;
    layer.name = name;
    layer.tiles.resize(static_cast<std::size_t>(m_width) *
                       static_cast<std::size_t>(m_height), 0);

    m_layers.push_back(std::move(layer));
}

// ----------------------------------------------------------------------------
// AddLayerFromTemplate (2D → 1D flattening)
// ----------------------------------------------------------------------------
void Tilemap::AddLayerFromTemplate(const ChunkTemplate::Layer& src)
{
    // Validate dimensions
    if (src.tiles.size() != static_cast<std::size_t>(m_height))
        throw std::runtime_error("Tilemap: Layer height mismatch.");

    for (const auto& row : src.tiles)
    {
        if (row.size() != static_cast<std::size_t>(m_width))
            throw std::runtime_error("Tilemap: Layer width mismatch.");
    }

    // Create a new 1D layer
    Layer layer;
    layer.name = src.name;
    layer.tiles.resize(static_cast<std::size_t>(m_width) *
                       static_cast<std::size_t>(m_height), 0);

    // Flatten 2D → 1D
    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            const std::size_t index =
                static_cast<std::size_t>(y) * m_width + x;

            layer.tiles[index] = src.tiles[y][x];
        }
    }

    m_layers.push_back(std::move(layer));
}

// ----------------------------------------------------------------------------
// LoadLayersFromTemplate
// ----------------------------------------------------------------------------
void Tilemap::LoadLayersFromTemplate(const std::vector<ChunkTemplate::Layer>& layers)
{
    m_layers.clear();
    m_layers.reserve(layers.size());

    for (const auto& l : layers)
        AddLayerFromTemplate(l);
}

// ----------------------------------------------------------------------------
// GetLayer (const)
// ----------------------------------------------------------------------------
const Tilemap::Layer& Tilemap::GetLayer(std::size_t index) const
{
    if (index >= m_layers.size())
        throw std::out_of_range("Tilemap: Layer index out of range.");

    return m_layers[index];
}

// ----------------------------------------------------------------------------
// GetLayer (mutable)
// ----------------------------------------------------------------------------
Tilemap::Layer& Tilemap::GetLayer(std::size_t index)
{
    if (index >= m_layers.size())
        throw std::out_of_range("Tilemap: Layer index out of range.");

    return m_layers[index];
}

// ----------------------------------------------------------------------------
// IsInBounds
// ----------------------------------------------------------------------------
bool Tilemap::IsInBounds(int x, int y) const noexcept
{
    return x >= 0 && x < m_width &&
           y >= 0 && y < m_height;
}

// ----------------------------------------------------------------------------
// GetTileID
// ----------------------------------------------------------------------------
int Tilemap::GetTileID(std::size_t layerIndex, int x, int y) const noexcept
{
    if (layerIndex >= m_layers.size())
        return -1;

    if (!IsInBounds(x, y))
        return -1;

    const auto& layer = m_layers[layerIndex];
    const std::size_t index = static_cast<std::size_t>(y) * m_width + x;
    return layer.tiles[index];
}

// ----------------------------------------------------------------------------
// SetTileID
// ----------------------------------------------------------------------------
void Tilemap::SetTileID(std::size_t layerIndex, int x, int y, int id) noexcept
{
    if (layerIndex >= m_layers.size())
        return;

    if (!IsInBounds(x, y))
        return;

    auto& layer = m_layers[layerIndex];
    const std::size_t index = static_cast<std::size_t>(y) * m_width + x;
    layer.tiles[index] = id;
}

} // namespace Game
