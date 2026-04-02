/**
 * TileConfig.h
 * ------------
 * Data-driven configuration for all tile types used in procedural level generation.
 *
 * This fulfills Task 5: Refactor Tile Placement to Use Data Driven Config.
 * Removes all hard-coded tile IDs and properties from the generator.
 */

#pragma once
#include <string>
#include <unordered_map>

struct TileProperties
{
    std::string name;           // e.g. "stone_floor"
    bool isSolid = false;
    bool isHazard = false;
    std::string hazardType;     // "spike", "lava", etc.
    int biomeVariant = 0;
    int difficultyWeight = 1;
};

class TileConfig
{
public:
    static bool LoadFromFile(const std::string& filepath);
    static const TileProperties& GetProperties(int tileId);

    static bool IsSolid(int tileId);
    static bool IsHazard(int tileId);
    static std::string GetHazardType(int tileId);

private:
    static std::unordered_map<int, TileProperties> tileMap;
    static TileProperties defaultProperties;
};
