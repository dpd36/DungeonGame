/**
 * ============================================================================
 * @file LoadBackdrops.cpp
 * @brief Loads BackdropRegistry.json into runtime BackdropRegistry.
 *
 * OVERVIEW
 * --------
 * This loader parses numeric backdrop stack definitions. Each stack contains
 * one or more ordered layers rendered back-to-front by BackdropRenderer.
 *
 * SystemLoader is the only legal file I/O boundary.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadBackdrops.h"

#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/Resources/BackdropRegistry.h"

#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace Game
{
    using json = nlohmann::json;

    namespace
    {
        static std::string ReadFileToString(const std::string& path)
        {
            std::ifstream file(path);
            if (!file.is_open())
            {
                throw std::runtime_error("LoadBackdrops: Failed to open file: " + path);
            }

            std::stringstream buffer;
            buffer << file.rdbuf();
            return buffer.str();
        }

        static BackdropRenderMode ParseMode(const std::string& mode)
        {
            if (mode == "tile_x")
                return BackdropRenderMode::TileX;

            if (mode == "tile_xy")
                return BackdropRenderMode::TileXY;

            return BackdropRenderMode::Cover;
        }

        static const char* ModeToString(BackdropRenderMode mode)
        {
            switch (mode)
            {
                case BackdropRenderMode::TileX:  return "tile_x";
                case BackdropRenderMode::TileXY: return "tile_xy";
                case BackdropRenderMode::Cover:
                default:                         return "cover";
            }
        }
    }

    bool LoadBackdrops::Load(const std::string& filePath, TextureManager& tm)
    {
        const std::string fileData = ReadFileToString(filePath);

        json root;
        try
        {
            root = json::parse(fileData);
        }
        catch (const std::exception& e)
        {
            Log::Error("LoadBackdrops",
                       "JSON parse error in %s: %s",
                       filePath.c_str(),
                       e.what());
            return false;
        }

        if (!root.is_object())
        {
            Log::Error("LoadBackdrops",
                       "Root JSON must be an object: %s",
                       filePath.c_str());
            return false;
        }

        for (auto stackIt = root.begin(); stackIt != root.end(); ++stackIt)
        {
            int stackId = 0;

            try
            {
                stackId = std::stoi(stackIt.key());
            }
            catch (const std::exception&)
            {
                Log::Error("LoadBackdrops",
                           "Backdrop stack key must be numeric: %s",
                           stackIt.key().c_str());
                return false;
            }

            const json& stackJson = stackIt.value();
            if (!stackJson.is_object())
            {
                Log::Error("LoadBackdrops",
                           "Backdrop stack %d must be an object",
                           stackId);
                return false;
            }

            BackdropStackDefinition stack;
            stack.id = stackId;
            stack.name = stackJson.value("name", "");
            stack.description = stackJson.value("description", "");

            if (!stackJson.contains("layers") ||
                !stackJson["layers"].is_array() ||
                stackJson["layers"].empty())
            {
                Log::Error("LoadBackdrops",
                           "Backdrop stack %d missing non-empty 'layers' array",
                           stackId);
                return false;
            }

            const json& layersJson = stackJson["layers"];

            int layerIndex = 0;
            for (const auto& layerJson : layersJson)
            {
                if (!layerJson.is_object())
                {
                    Log::Error("LoadBackdrops",
                               "Backdrop stack %d layer %d must be an object",
                               stackId,
                               layerIndex);
                    return false;
                }

                const std::string texturePathRel = layerJson.value("texture", "");
                if (texturePathRel.empty())
                {
                    Log::Error("LoadBackdrops",
                               "Backdrop stack %d layer %d missing texture path",
                               stackId,
                               layerIndex);
                    return false;
                }

                BackdropLayerDefinition layer;
                layer.texturePath = texturePathRel;
                layer.mode = ParseMode(layerJson.value("mode", "cover"));
                layer.parallaxX = layerJson.value("parallaxX", 0.0f);
                layer.parallaxY = layerJson.value("parallaxY", 0.0f);
                layer.overscan = layerJson.value("overscan", 1.0f);

                layer.textureId =
                    "backdrop_" +
                    std::to_string(stackId) +
                    "_layer_" +
                    std::to_string(layerIndex);

                const std::string absoluteTexturePath = GetProjectPath(texturePathRel);

                if (!tm.HasTexture(layer.textureId))
                {
                    if (!tm.LoadTexture(layer.textureId, absoluteTexturePath))
                    {
                        Log::Error("LoadBackdrops",
                                   "Failed to load backdrop stack %d layer %d texture: %s",
                                   stackId,
                                   layerIndex,
                                   absoluteTexturePath.c_str());
                        return false;
                    }
                }

                Log::Info("LoadBackdrops",
                          "Loaded backdrop stack %d layer %d: mode=%s texture=%s",
                          stackId,
                          layerIndex,
                          ModeToString(layer.mode),
                          texturePathRel.c_str());

                stack.layers.push_back(std::move(layer));
                ++layerIndex;
            }

            if (!BackdropRegistry::Register(stack))
            {
                Log::Error("LoadBackdrops",
                           "Failed to register backdrop stack %d",
                           stackId);
                return false;
            }
        }

        return true;
    }

} // namespace Game