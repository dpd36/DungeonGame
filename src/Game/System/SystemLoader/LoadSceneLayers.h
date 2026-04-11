#pragma once

#include <string>
#include <unordered_map>
#include <vector>

/**
 * @brief Represents a single scene layer definition loaded from SceneLayerSchema.json.
 *
 * Each layer defines:
 *  - id: Unique string identifier for referencing the layer in room/entity JSON.
 *  - order: Global rendering/update order. Lower values render first.
 *  - type: Semantic category (Tile, Entity, Overlay, Debug, etc.).
 *  - visible: Whether the layer is visible by default.
 *  - parallaxX/Y: 2D parallax multiplier applied by the camera.
 */
struct LayerDefinition
{
    std::string id;
    int order = 0;
    std::string type;
    bool visible = true;

    float parallaxX = 1.0f;
    float parallaxY = 1.0f;
};

/**
 * @brief Registry containing all layer definitions and a pre‑sorted list for rendering.
 *
 *  - layers: O(1) lookup by ID.
 *  - orderedLayers: Pre‑sorted by `order` for deterministic rendering.
 */
class LayerRegistry
{
public:
    std::unordered_map<std::string, LayerDefinition> layers;
    std::vector<LayerDefinition> orderedLayers;

    const std::vector<LayerDefinition>& GetOrderedLayers() const noexcept
    {
        return orderedLayers;
    }
};

/**
 * @brief Loads and validates SceneLayerSchema.json into a LayerRegistry.
 *
 * This loader performs:
 *  - File I/O (SystemLoader is the only legal boundary)
 *  - Schema validation
 *  - Duplicate ID/order checks
 *  - Construction of a deterministic LayerRegistry
 *
 * On failure, this loader throws std::runtime_error with explicit messages.
 */
class LoadSceneLayers
{
public:
    static LayerRegistry Load(const std::string& filePath);
};
