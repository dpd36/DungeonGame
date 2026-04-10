#include "Game/System/SystemLoader/LoadSceneLayers.h"
#include <stdexcept>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

/**
 * @brief Reads an entire file into a string.
 */
static std::string ReadFileToString(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        throw std::runtime_error("LoadSceneLayers: Failed to open file: " + path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

LayerRegistry LoadSceneLayers::Load(const std::string& filePath)
{
    // -----------------------------
    // 1. Read and parse JSON file
    // -----------------------------
    const std::string fileData = ReadFileToString(filePath);

    json root;
    try
    {
        root = json::parse(fileData);
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(
            std::string("LoadSceneLayers: JSON parse error in ") + filePath + ": " + e.what()
        );
    }

    if (!root.is_object())
    {
        throw std::runtime_error("LoadSceneLayers: Root JSON must be an object.");
    }

    if (!root.contains("layers"))
    {
        throw std::runtime_error("LoadSceneLayers: Missing required 'layers' block.");
    }

    const json& layersJson = root["layers"];
    if (!layersJson.is_object())
    {
        throw std::runtime_error("LoadSceneLayers: 'layers' must be an object.");
    }

    LayerRegistry registry;

    // -----------------------------
    // 2. Parse each layer definition
    // -----------------------------
    for (auto it = layersJson.begin(); it != layersJson.end(); ++it)
    {
        const std::string key = it.key();
        const json& layerJson = it.value();

        if (!layerJson.is_object())
        {
            throw std::runtime_error("LoadSceneLayers: Layer '" + key + "' must be an object.");
        }

        LayerDefinition def;

        // id
        if (!layerJson.contains("id") || !layerJson["id"].is_string())
        {
            throw std::runtime_error("LoadSceneLayers: Layer '" + key + "' missing string 'id'.");
        }
        def.id = layerJson["id"].get<std::string>();

        // order
        if (!layerJson.contains("order") || !layerJson["order"].is_number_integer())
        {
            throw std::runtime_error("LoadSceneLayers: Layer '" + key + "' missing integer 'order'.");
        }
        def.order = layerJson["order"].get<int>();

        // type
        if (!layerJson.contains("type") || !layerJson["type"].is_string())
        {
            throw std::runtime_error("LoadSceneLayers: Layer '" + key + "' missing string 'type'.");
        }
        def.type = layerJson["type"].get<std::string>();

        // visible
        if (!layerJson.contains("visible") || !layerJson["visible"].is_boolean())
        {
            throw std::runtime_error("LoadSceneLayers: Layer '" + key + "' missing boolean 'visible'.");
        }
        def.visible = layerJson["visible"].get<bool>();

        // parallax
        if (!layerJson.contains("parallax") || !layerJson["parallax"].is_array() || layerJson["parallax"].size() != 2)
        {
            throw std::runtime_error("LoadSceneLayers: Layer '" + key + "' must have parallax array of size 2.");
        }
        def.parallaxX = layerJson["parallax"][0].get<float>();
        def.parallaxY = layerJson["parallax"][1].get<float>();

        // Duplicate ID check
        if (registry.layers.count(def.id) > 0)
        {
            throw std::runtime_error("LoadSceneLayers: Duplicate layer id '" + def.id + "'.");
        }

        registry.layers[def.id] = def;
        registry.orderedLayers.push_back(def);
    }

    // -----------------------------
    // 3. Sort layers by order
    // -----------------------------
    std::sort(
        registry.orderedLayers.begin(),
        registry.orderedLayers.end(),
        [](const LayerDefinition& a, const LayerDefinition& b)
        {
            return a.order < b.order;
        }
    );

    // -----------------------------
    // 4. Validate duplicate order values
    // -----------------------------
    for (size_t i = 1; i < registry.orderedLayers.size(); ++i)
    {
        if (registry.orderedLayers[i].order == registry.orderedLayers[i - 1].order)
        {
            throw std::runtime_error(
                "LoadSceneLayers: Duplicate layer order value detected: " +
                std::to_string(registry.orderedLayers[i].order)
            );
        }
    }

    return registry;
}
