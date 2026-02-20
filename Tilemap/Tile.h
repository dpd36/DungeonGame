/**
 * Tile.h
 * ------
 * Represents a single tile in the Tilemap. Designed for expandability:
 * new gameplay, rendering, and collision properties can be added without
 * breaking existing systems.
 */

#pragma once
#include <unordered_map>
#include <string>

struct Tile {
    int id = 0;                // Tile type or sprite index

    // Collision properties (SCRUM-64)
    bool isSolid = false;      // Blocks movement
    bool isOneWay = false;     // Allows upward pass-through

    // Optional future expansion (not used yet)
    // These allow the tile system to grow without redesign.
    std::unordered_map<std::string, std::string> customProperties;
};
