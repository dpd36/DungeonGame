#pragma once

/**
 * ============================================================================
 * @file WorldNode.h
 * @brief Runtime graph node representing one placed chunk instance.
 * ============================================================================
 */

#include "Game/World/ChunkTemplate.h"

#include <string>
#include <vector>

namespace Game
{
    enum class WorldDirection
    {
        None,
        Left,
        Right,
        Up,
        Down,
        Backwall
    };

    inline WorldDirection WorldDirectionFromString(const std::string& value)
    {
        if (value == "left")   return WorldDirection::Left;
        if (value == "right")  return WorldDirection::Right;
        if (value == "up")     return WorldDirection::Up;
        if (value == "down")   return WorldDirection::Down;
        if (value == "backwall") return WorldDirection::Backwall;
        return WorldDirection::None;
    }

    inline const char* WorldDirectionToString(WorldDirection dir)
    {
        switch (dir)
        {
            case WorldDirection::Left:  return "left";
            case WorldDirection::Right: return "right";
            case WorldDirection::Up:    return "up";
            case WorldDirection::Down:  return "down";
            case WorldDirection::Backwall: return "backwall";
            default:                    return "none";
        }
    }

    struct WorldConnector
    {
        std::string id;

        WorldDirection direction = WorldDirection::None;

        int localTileX = 0;
        int localTileY = 0;

        int worldTileX = 0;
        int worldTileY = 0;
    };

    struct WorldNode
    {
        int nodeId = 0;

        int chunkId = 0;
        int biomeId = 0;

        int worldTileX = 0;
        int worldTileY = 0;
        int worldTileZ = 0;

        int widthTiles = 0;
        int heightTiles = 0;

        std::vector<WorldConnector> entrances;
        std::vector<WorldConnector> exits;

        static WorldNode FromChunkTemplate(int nodeId,
                                           const ChunkTemplate& chunk,
                                           int worldTileX,
                                           int worldTileY,
                                           int worldTileZ = 0)
        {
            WorldNode node{};

            node.nodeId = nodeId;
            node.chunkId = chunk.id;
            node.biomeId = chunk.biomeId;

            node.worldTileX = worldTileX;
            node.worldTileY = worldTileY;
            node.worldTileZ = worldTileZ;

            node.widthTiles = chunk.width;
            node.heightTiles = chunk.height;

            for (const auto& marker : chunk.entrances)
            {
                WorldConnector c{};
                c.id = marker.type;
                c.direction = WorldDirectionFromString(marker.type);
                c.localTileX = marker.x;
                c.localTileY = marker.y;
                c.worldTileX = worldTileX + marker.x;
                c.worldTileY = worldTileY + marker.y;
                node.entrances.push_back(c);
            }

            for (const auto& marker : chunk.exits)
            {
                WorldConnector c{};
                c.id = marker.type;
                c.direction = WorldDirectionFromString(marker.type);
                c.localTileX = marker.x;
                c.localTileY = marker.y;
                c.worldTileX = worldTileX + marker.x;
                c.worldTileY = worldTileY + marker.y;
                node.exits.push_back(c);
            }

            return node;
        }
    };
}