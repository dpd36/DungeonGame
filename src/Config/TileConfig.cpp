/**
 * TileConfig.cpp
 * --------------
 * Implements data-driven tile configuration using nlohmann::json.
 *
 * All tile placement logic now reads from this config instead of hard-coded values.
 */

#include "TileConfig.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

using json = nlohmann::json;

std::unordered_map<int, TileProperties> TileConfig::tileMap;
TileProperties TileConfig::defaultProperties;

bool TileConfig::LoadFromFile(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[TileConfig] ERROR: Failed to open " << filepath << std::endl;
        return false;
    }

    json j;
    file >> j;

    if (!j.contains("tiles") || !j["tiles"].is_object()) {
        std::cerr << "[TileConfig] ERROR: Invalid format - missing 'tiles' object" << std::endl;
        return false;
    }

    tileMap.clear();

    for (auto& [key, value] : j["tiles"].items()) {
        int id = std::stoi(key);
        TileProperties props;

        props.name            = value.value("name", "unknown");
        props.isSolid         = value.value("isSolid", false);
        props.isHazard        = value.value("isHazard", false);
        props.hazardType      = value.value("hazardType", "");
        props.biomeVariant    = value.value("biomeVariant", 0);
        props.difficultyWeight = value.value("difficultyWeight", 1);

        tileMap[id] = props;
    }

    std::cout << "[TileConfig] SUCCESS: Loaded " << tileMap.size() 
              << " tile definitions from " << filepath << std::endl;
    return true;
}

const TileProperties& TileConfig::GetProperties(int tileId)
{
    auto it = tileMap.find(tileId);
    return (it != tileMap.end()) ? it->second : defaultProperties;
}

bool TileConfig::IsSolid(int tileId)     { return GetProperties(tileId).isSolid; }
bool TileConfig::IsHazard(int tileId)    { return GetProperties(tileId).isHazard; }
std::string TileConfig::GetHazardType(int tileId) { return GetProperties(tileId).hazardType; }
